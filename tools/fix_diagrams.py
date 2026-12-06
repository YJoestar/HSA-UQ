#!/usr/bin/env python3
"""
HSA-UQ Diagram Fixer.

Fixes common SVG quality issues in existing diagrams:
1. Adds missing <title> elements for accessibility.
2. Wraps long single-line text to prevent canvas clipping.
3. Widens canvas when text still overflows after wrapping.
4. Adds role='img', aria-labelledby, and <desc> where missing.

Does NOT regenerate diagrams from source (matplotlib unavailable).
Operates on existing SVG files directly.
"""

from __future__ import annotations

import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

NAMESPACE = "http://www.w3.org/2000/svg"
ET.register_namespace("", NAMESPACE)

MAX_CHARS_PER_LINE = 95  # conservative wrap limit for ~15px text
FONT_ESTIMATE_CHARS_PER_PT = 0.6  # rough estimate


def estimate_text_width(text: str, font_size_px: float) -> float:
    """Rough estimate of text width in points."""
    return len(text) * font_size_px * FONT_ESTIMATE_CHARS_PER_PT


def wrap_text(text: str, max_chars: int) -> list[str]:
    """Wrap text into lines of at most max_chars, breaking on spaces."""
    words = text.split()
    lines: list[str] = []
    current = ""
    for word in words:
        if not current:
            current = word
        elif len(current) + 1 + len(word) <= max_chars:
            current += " " + word
        else:
            lines.append(current)
            current = word
    if current:
        lines.append(current)
    return lines


def fix_svg(path: Path) -> dict[str, int]:
    """Fix a single SVG file. Returns counts of changes made."""
    changes: dict[str, int] = {
        "title_added": 0,
        "desc_added": 0,
        "role_added": 0,
        "aria_added": 0,
        "text_wrapped": 0,
        "canvas_widened": 0,
    }

    try:
        tree = ET.parse(path)
    except ET.ParseError as exc:
        print(f"  SKIP (parse error): {path}: {exc}")
        return changes

    root = tree.getroot()

    # --- Ensure <title> element ---
    titles = root.findall(f"{{{NAMESPACE}}}title")
    if not titles:
        title = ET.Element(f"{{{NAMESPACE}}}title")
        title.text = path.stem.replace("-", " ").title()
        root.insert(0, title)
        changes["title_added"] += 1

    # --- Ensure <desc> element ---
    descs = root.findall(f"{{{NAMESPACE}}}desc")
    if not descs:
        desc = ET.Element(f"{{{NAMESPACE}}}desc")
        desc.text = f"Diagram: {path.stem.replace('-', ' ')}"
        # Insert after title
        insert_idx = 0
        for i, child in enumerate(root):
            if child.tag == f"{{{NAMESPACE}}}title":
                insert_idx = i + 1
                break
        root.insert(insert_idx, desc)
        changes["desc_added"] += 1

    # --- Ensure role="img" ---
    if root.get("role") != "img":
        root.set("role", "img")
        changes["role_added"] += 1

    # --- Ensure aria-labelledby ---
    title_ids = [t.get("id") for t in root.findall(f"{{{NAMESPACE}}}title") if t.get("id")]
    desc_ids = [d.get("id") for d in root.findall(f"{{{NAMESPACE}}}desc") if d.get("id")]
    labelled_ids = title_ids + desc_ids
    if labelled_ids and root.get("aria-labelledby") is None:
        root.set("aria-labelledby", " ".join(labelled_ids))
        changes["aria_added"] += 1

    # --- Fix text clipping ---
    text_elements = root.findall(f".//{{{NAMESPACE}}}text")
    for text_elem in text_elements:
        content = text_elem.text or ""
        if not content.strip():
            continue

        # Parse font size
        style = text_elem.get("style", "")
        font_size_match = re.search(r"font-size:\s*([\d.]+)px", style)
        font_size = float(font_size_match.group(1)) if font_size_match else 12.0

        x = text_elem.get("x")
        x_val = float(x) if x else 0.0

        # Get canvas width
        viewbox = root.get("viewBox", "")
        canvas_w = None
        if viewbox:
            parts = viewbox.split()
            if len(parts) == 4:
                try:
                    canvas_w = float(parts[2])
                except ValueError:
                    pass

        if canvas_w is None:
            continue

        # Check if text extends beyond canvas
        est_width = estimate_text_width(content, font_size)
        if x_val + est_width > canvas_w + 2:
            # Wrap the text
            max_chars = int((canvas_w - x_val - 5) / (font_size * FONT_ESTIMATE_CHARS_PER_PT))
            max_chars = max(max_chars, 20)  # minimum reasonable wrap width
            lines = wrap_text(content, max_chars)

            if len(lines) > 1:
                # Replace single text with multiple tspans
                y_val = text_elem.get("y")
                y_base = float(y_val) if y_val else 0.0

                # Clear original text content
                text_elem.text = None

                # Remove any existing tspans
                for tspan in text_elem.findall(f"{{{NAMESPACE}}}tspan"):
                    text_elem.remove(tspan)

                line_height = font_size * 1.25
                for i, line in enumerate(lines):
                    tspan = ET.Element(f"{{{NAMESPACE}}}tspan")
                    tspan.text = line
                    tspan.set("x", str(x_val))
                    tspan.set("y", str(y_base + i * line_height))
                    # Preserve style
                    tspan.set("style", style)
                    text_elem.append(tspan)

                changes["text_wrapped"] += 1

    # Re-check canvas width after wrapping (some text may still overflow)
    # If viewBox is too narrow, widen it
    viewbox = root.get("viewBox")
    if viewbox:
        parts = [float(p) for p in viewbox.split()]
        vx, vy, vw, vh = parts
        width_attr = root.get("width")
        height_attr = root.get("height")

        # Check if any element extends beyond canvas
        needs_widen = False
        for elem in root.iter():
            tag = elem.tag
            if tag == f"{{{NAMESPACE}}}text":
                content = elem.text or ""
                if not content.strip():
                    continue
                style = elem.get("style", "")
                fs_match = re.search(r"font-size:\s*([\d.]+)px", style)
                fs = float(fs_match.group(1)) if fs_match else 12.0
                x = float(elem.get("x", "0"))
                est_w = estimate_text_width(content, fs)
                if x + est_w > vw + 5:
                    needs_widen = True
                    break
            elif tag == f"{{{NAMESPACE}}}rect":
                x = float(elem.get("x", "0"))
                w = float(elem.get("width", "0"))
                if x + w > vw + 2:
                    needs_widen = True
                    break

        if needs_widen:
            new_w = vw + 50  # add 50pt margin
            root.set("viewBox", f"{vx} {vy} {new_w} {vh}")
            if width_attr:
                root.set("width", f"{new_w}pt")
            changes["canvas_widened"] += 1

    # Write back
    tree.write(path, encoding="utf-8", xml_declaration=True)
    return changes


def main() -> None:
    svg_dirs = [
        Path("docs/assets/architecture"),
        Path("docs/assets/scientific"),
        Path("docs/assets/logo"),
        Path("resources/icons"),
        Path("resources/branding"),
    ]

    total_changes: dict[str, int] = {}

    for directory in svg_dirs:
        if not directory.exists():
            continue
        for svg_file in sorted(directory.rglob("*.svg")):
            changes = fix_svg(svg_file)
            total_changed = sum(changes.values())
            if total_changed > 0:
                print(f"  {svg_file}: {changes}")
                for k, v in changes.items():
                    total_changes[k] = total_changes.get(k, 0) + v

    print()
    print("Total changes:")
    for k, v in sorted(total_changes.items()):
        print(f"  {k}: {v}")


if __name__ == "__main__":
    main()
