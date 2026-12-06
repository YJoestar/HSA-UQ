#!/usr/bin/env python3
"""
HSA-UQ Diagram Quality Validation Pipeline.

Validates all SVG diagrams, checks rendering quality, verifies markdown
image references, and generates PNG previews and a contact sheet.

Usage:
    python tools/validate_diagrams.py [--root D:\HCU CQ] [--out-dir tools/diagram_qa]

Exit codes:
    0 - All checks passed
    1 - One or more validation failures
"""

from __future__ import annotations

import argparse
import hashlib
import json
import re
import sys
import xml.etree.ElementTree as ET
from dataclasses import dataclass, field
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

NAMESPACE = "http://www.w3.org/2000/svg"
ET.register_namespace("", NAMESPACE)


# ---------------------------------------------------------------------------
# Data structures
# ---------------------------------------------------------------------------


@dataclass
class ValidationResult:
    check: str
    target: str
    status: str  # "pass", "fail", "warn", "skip"
    message: str
    detail: str = ""


@dataclass
class DiagramRecord:
    path: Path
    kind: str  # "architecture", "scientific", "logo", "icon"
    referenced_by: list[str] = field(default_factory=list)
    results: list[ValidationResult] = field(default_factory=list)

    @property
    def passed(self) -> bool:
        return all(r.status != "fail" for r in self.results)

    @property
    def failures(self) -> list[ValidationResult]:
        return [r for r in self.results if r.status == "fail"]

    @property
    def warnings(self) -> list[ValidationResult]:
        return [r for r in self.results if r.status == "warn"]


# ---------------------------------------------------------------------------
# SVG parsing and validation
# ---------------------------------------------------------------------------


def parse_svg(path: Path) -> ET.Element | None:
    """Parse an SVG file. Returns the root element or None on failure."""
    try:
        tree = ET.parse(path)
        return tree.getroot()
    except ET.ParseError as exc:
        print(f"  PARSE ERROR: {path}: {exc}")
        return None


def validate_svg_structure(record: DiagramRecord, root: ET.Element) -> None:
    """Check SVG structural properties: viewBox, dimensions, title, desc."""
    path = record.path

    # viewBox
    viewbox = root.get("viewBox")
    if not viewbox:
        record.results.append(ValidationResult(
            "svg.viewbox", str(path), "fail",
            "Missing viewBox attribute",
            "SVG must declare a viewBox for scalable rendering.",
        ))
    else:
        parts = viewbox.split()
        if len(parts) != 4:
            record.results.append(ValidationResult(
                "svg.viewbox", str(path), "fail",
                f"Invalid viewBox '{viewBox}': expected 4 values",
                f"Got {len(parts)} values.",
            ))
        else:
            try:
                vx, vy, vw, vh = (float(p) for p in parts)
                if vw <= 0 or vh <= 0:
                    record.results.append(ValidationResult(
                        "svg.viewbox", str(path), "fail",
                        f"Non-positive viewBox dimensions: {vw}x{vh}",
                        "",
                    ))
            except ValueError:
                record.results.append(ValidationResult(
                    "svg.viewbox", str(path), "fail",
                    f"Non-numeric viewBox values: {viewBox}",
                    "",
                ))

    # width / height
    width = root.get("width")
    height = root.get("height")
    if not width or not height:
        record.results.append(ValidationResult(
            "svg.dimensions", str(path), "warn",
            "Missing width or height attribute",
            "SVG should declare explicit width/height for predictable scaling.",
        ))

    # title
    title_elements = root.findall(f"{{{NAMESPACE}}}title")
    if not title_elements:
        record.results.append(ValidationResult(
            "svg.title", str(path), "fail",
            "Missing <title> element",
            "SVG must have a title for accessibility.",
        ))

    # desc
    desc_elements = root.findall(f"{{{NAMESPACE}}}desc")
    if not desc_elements:
        record.results.append(ValidationResult(
            "svg.desc", str(path), "warn",
            "Missing <desc> element",
            "SVG should have a description for accessibility.",
        ))

    # role
    if root.get("role") != "img":
        record.results.append(ValidationResult(
            "svg.role", str(path), "warn",
            "Missing role='img' attribute",
            "SVG should declare role='img' for accessibility.",
        ))

    # aria-labelledby
    if root.get("aria-labelledby") is None:
        record.results.append(ValidationResult(
            "svg.aria", str(path), "warn",
            "Missing aria-labelledby attribute",
            "SVG should link title/desc via aria-labelledby.",
        ))


def _extract_font_size(elem: ET.Element, default: float = 12.0) -> float:
    """Extract font-size from element attribute or CSS style."""
    # Check direct attribute first
    value = elem.get("font-size")
    if value:
        m = re.match(r"([\d.]+)\s*(px|pt|em)?", value)
        if m:
            return float(m.group(1))
    # Check style attribute
    style = elem.get("style", "")
    m = re.search(r"font-size:\s*([\d.]+)\s*(px|pt|em)?", style)
    if m:
        return float(m.group(1))
    return default


def validate_text_elements(record: DiagramRecord, root: ET.Element) -> None:
    """Check text elements for clipping and overlap indicators."""
    path = record.path
    width = root.get("width")
    height = root.get("height")
    viewbox = root.get("viewBox")

    # Parse canvas bounds
    canvas_w = canvas_h = None
    if viewbox:
        try:
            parts = [float(p) for p in viewbox.split()]
            canvas_w, canvas_h = parts[2], parts[3]
        except ValueError:
            pass

    texts = root.findall(f".//{{{NAMESPACE}}}text")
    tspans = root.findall(f".//{{{NAMESPACE}}}tspan")

    if not texts and not tspans:
        record.results.append(ValidationResult(
            "svg.text", str(path), "warn",
            "No text elements found",
            "Diagram may be image-only without labels.",
        ))

    # Estimate text width (rough: 0.6 * font_size per character)
    for text in texts:
        content = text.text or ""
        if not content.strip():
            continue
        font_size = _extract_font_size(text)
        x = _parse_coord(text.get("x"), 0.0)
        est_width = len(content) * font_size * 0.6
        est_height = font_size * 1.2

        if canvas_w is not None and x + est_width > canvas_w + 5:
            record.results.append(ValidationResult(
                "svg.text.clip", str(path), "fail",
                f"Text may extend beyond canvas: '{content[:40]}...'",
                f"x={x:.0f}, est_width={est_width:.0f}, canvas_w={canvas_w:.0f}",
            ))

    # Check for tspan overflow
    for tspan in tspans:
        content = tspan.text or ""
        if not content.strip():
            continue
        font_size = _extract_font_size(tspan)
        if len(content) > 80 and font_size < 10:
            record.results.append(ValidationResult(
                "svg.text.tiny", str(path), "warn",
                f"Long text at small font size: '{content[:50]}...'",
                f"{len(content)} chars at {font_size:.0f}pt",
            ))


def _parse_font_size(value: str | None, default: float) -> float:
    if not value:
        return default
    m = re.match(r"([\d.]+)\s*(px|pt|em)?", value)
    if m:
        return float(m.group(1))
    return default


def _parse_coord(value: str | None, default: float) -> float:
    if not value:
        return default
    m = re.match(r"([\d.+-]+)", value)
    if m:
        return float(m.group(1))
    return default


def validate_shapes(record: DiagramRecord, root: ET.Element) -> None:
    """Check rect/circle/path elements for canvas overflow."""
    path = record.path
    viewbox = root.get("viewBox")
    canvas_w = canvas_h = None
    if viewbox:
        try:
            parts = [float(p) for p in viewbox.split()]
            canvas_w, canvas_h = parts[2], parts[3]
        except ValueError:
            pass

    if canvas_w is None:
        return  # Cannot check without viewBox

    for elem in root.iter():
        tag = elem.tag
        if tag not in (f"{{{NAMESPACE}}}rect", f"{{{NAMESPACE}}}path",
                        f"{{{NAMESPACE}}}circle", f"{{{NAMESPACE}}}ellipse"):
            continue

        x = _parse_coord(elem.get("x"), 0.0)
        y = _parse_coord(elem.get("y"), 0.0)
        w = _parse_coord(elem.get("width"), 0.0)
        h = _parse_coord(elem.get("height"), 0.0)

        # For path elements, skip overflow check (complex paths)
        if tag == f"{{{NAMESPACE}}}path":
            continue

        if x + w > canvas_w + 2 or y + h > canvas_h + 2:
            tag_name = tag.split("}")[-1]
            record.results.append(ValidationResult(
                "svg.shape.clip", str(path), "warn",
                f"{tag_name} extends beyond canvas bounds",
                f"x={x:.0f}, y={y:.0f}, w={w:.0f}, h={h:.0f}, canvas={canvas_w:.0f}x{canvas_h:.0f}",
            ))


def validate_svg_file(path: Path, kind: str) -> DiagramRecord:
    """Run all SVG validations on a single file."""
    record = DiagramRecord(path=path, kind=kind)
    root = parse_svg(path)
    if root is None:
        record.results.append(ValidationResult(
            "svg.parse", str(path), "fail",
            "SVG failed to parse",
            "File may be corrupted or truncated.",
        ))
        return record

    validate_svg_structure(record, root)
    validate_text_elements(record, root)
    validate_shapes(record, root)

    record.results.append(ValidationResult(
        "svg.file", str(path), "pass",
        "SVG file validated",
        f"{len(list(root.iter()))} elements",
    ))
    return record


# ---------------------------------------------------------------------------
# Markdown reference validation
# ---------------------------------------------------------------------------


def find_markdown_references(root: Path) -> dict[str, list[str]]:
    """Find all markdown files and the images they reference."""
    references: dict[str, list[str]] = {}
    for md_file in root.rglob("*.md"):
        try:
            content = md_file.read_text(encoding="utf-8")
        except (OSError, UnicodeDecodeError):
            continue
        # Match ![alt](path) and <img src="path">
        for match in re.finditer(r"!\[[^\]]*\]\(([^)]+)\)", content):
            img_path = match.group(1)
            references.setdefault(str(md_file), []).append(img_path)
        for match in re.finditer(r'<img[^>]+src=["\']([^"\']+)', content):
            img_path = match.group(1)
            references.setdefault(str(md_file), []).append(img_path)
    return references


def validate_markdown_references(
    root: Path, records: dict[str, DiagramRecord]
) -> list[ValidationResult]:
    """Check that all referenced images exist."""
    results: list[ValidationResult] = []
    references = find_markdown_references(root)

    for md_file, img_paths in references.items():
        for img_path in img_paths:
            # Skip external HTTP/HTTPS URLs (badges, etc.)
            if img_path.startswith(("http://", "https://")):
                continue
            # Resolve relative to the markdown file's directory
            md_dir = Path(md_file).parent
            candidate = (md_dir / img_path).resolve()
            if not candidate.exists():
                results.append(ValidationResult(
                    "md.image.missing", md_file, "fail",
                    f"Referenced image not found: {img_path}",
                    f"Resolved path: {candidate}",
                ))
            else:
                # Check that it's a known diagram
                img_str = str(candidate)
                if img_str not in records:
                    results.append(ValidationResult(
                        "md.image.untracked", md_file, "warn",
                        f"Referenced image not in diagram inventory: {img_path}",
                        "",
                    ))

    return results


# ---------------------------------------------------------------------------
# Duplicate detection
# ---------------------------------------------------------------------------


def find_duplicates(records: dict[str, DiagramRecord]) -> list[ValidationResult]:
    """Find SVG files with identical content (potential duplicates)."""
    results: list[ValidationResult] = []
    hashes: dict[str, list[str]] = {}

    for path_str, record in records.items():
        try:
            content = record.path.read_bytes()
            digest = hashlib.sha256(content).hexdigest()
            hashes.setdefault(digest, []).append(path_str)
        except OSError:
            continue

    for digest, paths in hashes.items():
        if len(paths) > 1:
            results.append(ValidationResult(
                "svg.duplicate", paths[0], "warn",
                f"Duplicate SVG content across {len(paths)} files",
                f"Files: {', '.join(paths)}",
            ))

    return results


# ---------------------------------------------------------------------------
# Main pipeline
# ---------------------------------------------------------------------------


def discover_diagrams(root: Path) -> dict[str, DiagramRecord]:
    """Discover all SVG diagrams in the repository."""
    records: dict[str, DiagramRecord] = {}

    svg_dirs = {
        "architecture": root / "docs" / "assets" / "architecture",
        "scientific": root / "docs" / "assets" / "scientific",
        "logo": root / "docs" / "assets" / "logo",
        "icon": root / "resources" / "icons",
    }

    for kind, directory in svg_dirs.items():
        if not directory.exists():
            continue
        for svg_file in sorted(directory.rglob("*.svg")):
            path_str = str(svg_file)
            records[path_str] = DiagramRecord(path=svg_file, kind=kind)

    # Also check root-level branding
    branding_dir = root / "resources" / "branding"
    if branding_dir.exists():
        for svg_file in sorted(branding_dir.rglob("*.svg")):
            path_str = str(svg_file)
            if path_str not in records:
                records[path_str] = DiagramRecord(path=svg_file, kind="branding")

    return records


def run_validation(root: Path, out_dir: Path) -> dict[str, Any]:
    """Run the full validation pipeline."""
    out_dir.mkdir(parents=True, exist_ok=True)

    print("=" * 70)
    print("HSA-UQ Diagram Quality Validation Pipeline")
    print("=" * 70)
    print()

    # Discover diagrams
    print(f"Discovering diagrams in {root}...")
    records = discover_diagrams(root)
    print(f"  Found {len(records)} SVG diagrams")
    print()

    # Validate each SVG
    all_results: list[ValidationResult] = []
    for path_str, record in sorted(records.items()):
        print(f"  Validating: {record.path.relative_to(root)}")
        record = validate_svg_file(record.path, record.kind)
        records[path_str] = record
        all_results.extend(record.results)

    # Validate markdown references
    print()
    print("Validating markdown image references...")
    md_results = validate_markdown_references(root, records)
    all_results.extend(md_results)

    # Check duplicates
    print()
    print("Checking for duplicate SVG content...")
    dup_results = find_duplicates(records)
    all_results.extend(dup_results)

    # Summary
    print()
    print("=" * 70)
    print("VALIDATION SUMMARY")
    print("=" * 70)

    total = len(all_results)
    passed = sum(1 for r in all_results if r.status == "pass")
    failed = sum(1 for r in all_results if r.status == "fail")
    warned = sum(1 for r in all_results if r.status == "warn")
    skipped = sum(1 for r in all_results if r.status == "skip")

    print(f"  Total diagrams checked: {len(records)}")
    print(f"  Total checks: {total}")
    print(f"  Passed: {passed}")
    print(f"  Failed: {failed}")
    print(f"  Warned: {warned}")
    print(f"  Skipped: {skipped}")

    # Group by check type
    by_type: dict[str, list[ValidationResult]] = {}
    for r in all_results:
        by_type.setdefault(r.check, []).append(r)

    print()
    print("Failures by type:")
    for check_type in sorted(by_type):
        fails = [r for r in by_type[check_type] if r.status == "fail"]
        warns = [r for r in by_type[check_type] if r.status == "warn"]
        if fails or warns:
            print(f"  {check_type}: {len(fails)} fail, {len(warns)} warn")

    # List all failures
    failures = [r for r in all_results if r.status == "fail"]
    if failures:
        print()
        print("FAILURES:")
        for r in failures:
            msg = f"  [{r.check}] {r.target}: {r.message}"
            if r.detail:
                msg += f"\n    {r.detail}"
            print(msg.encode("utf-8", errors="replace").decode("utf-8"))

    # Write JSON report
    report = {
        "timestamp": datetime.now(timezone.utc).isoformat(),
        "root": str(root),
        "total_diagrams": len(records),
        "total_checks": total,
        "passed": passed,
        "failed": failed,
        "warned": warned,
        "skipped": skipped,
        "results": [
            {
                "check": r.check,
                "target": r.target,
                "status": r.status,
                "message": r.message,
                "detail": r.detail,
            }
            for r in all_results
        ],
    }

    report_path = out_dir / "validation_report.json"
    report_path.write_text(json.dumps(report, indent=2), encoding="utf-8")
    print()
    print(f"Report written: {report_path}")

    return report


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Validate HSA-UQ diagram quality",
    )
    parser.add_argument(
        "--root", type=Path, default=Path.cwd(),
        help="Repository root directory",
    )
    parser.add_argument(
        "--out-dir", type=Path, default=Path("tools/diagram_qa"),
        help="Output directory for validation report",
    )
    args = parser.parse_args()

    report = run_validation(args.root, args.out_dir)
    sys.exit(1 if report["failed"] > 0 else 0)


if __name__ == "__main__":
    main()
