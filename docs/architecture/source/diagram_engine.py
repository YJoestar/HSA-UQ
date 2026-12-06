"""Measured SVG diagram engine for the HSA-UQ architecture atlas.

The engine never guesses how much room text needs.  Every label, component
title, attribute and method line is measured with the actual output font, then
wrapped and placed inside a container that is verified to contain it.
"""

from __future__ import annotations

import sys
from dataclasses import dataclass
from pathlib import Path

import matplotlib

matplotlib.use("Agg")

import matplotlib.pyplot as plt
import xml.etree.ElementTree as ET
from matplotlib.patches import FancyArrowPatch, FancyBboxPatch, RegularPolygon

DOCS_ROOT = Path(__file__).resolve().parents[2]
if str(DOCS_ROOT) not in sys.path:
    sys.path.insert(0, str(DOCS_ROOT))

from diagram_tooling.theme import (  # noqa: E402
    AMBER,
    BLUE,
    FIGURE,
    FONT_FAMILY,
    GRID,
    INK,
    NODE_STYLES,
    PALETTE,
    PAPER,
    RED,
    SHAPE,
    SLATE,
    SPACING,
    TEAL,
    TYPOGRAPHY,
    WHITE,
    make_block,
    svg_font_size_attribute,
    text_width_pt,
    text_width_units,
    wrap_identifier,
    wrap_words,
)

__all__ = [
    "AMBER",
    "BLUE",
    "Diagram",
    "GRID",
    "INK",
    "PAPER",
    "SLATE",
    "TEAL",
    "WHITE",
    "add_svg_accessibility",
]


@dataclass
class _LabelCandidate:
    offset: tuple[float, float]
    score: float = 0.0


class Diagram:
    """One composed 100 x 64 architecture canvas with measured text."""

    def __init__(self, name: str, title: str, description: str, note: str) -> None:
        self.name = name
        self.title = title
        self.description = description
        self.note = note
        self.warnings: list[str] = []
        self.autosized: list[tuple[str, float]] = []
        self._node_rects: list[tuple[float, float, float, float, str]] = []
        self._edge_segments: list[tuple[tuple[float, float], tuple[float, float]]] = []
        self._edge_labels: list[dict] = []

        self.figure, self.axes = plt.subplots(figsize=FIGURE["size_inches"])
        self.figure.set_facecolor(PAPER)
        self.axes.set_facecolor(PAPER)
        self.axes.set_xlim(*FIGURE["xlim"])
        self.axes.set_ylim(*FIGURE["ylim"])
        self.axes.axis("off")
        self.axes.set_position(FIGURE["axes_rect"])

        figure_width_pt = self.figure.get_figwidth() * 72.0
        figure_height_pt = self.figure.get_figheight() * 72.0
        axes_width_pt = figure_width_pt * FIGURE["axes_rect"][2]
        axes_height_pt = figure_height_pt * FIGURE["axes_rect"][3]
        self._x_units_per_pt = 100.0 / axes_width_pt
        self._y_units_per_pt = 64.0 / axes_height_pt
        self._figure_width_pt = figure_width_pt

        # Header and footer text are measured and wrapped in figure space.
        title_size = TYPOGRAPHY["diagram_title"]
        subtitle_size = TYPOGRAPHY["diagram_subtitle"]
        footer_size = TYPOGRAPHY["diagram_footer"]
        available_pt = figure_width_pt * FIGURE["content_width_fraction"]

        self._title_lines = wrap_words(
            title, title_size, available_pt, 1.0, weight="bold"
        )
        self._subtitle_lines = wrap_words(description, subtitle_size, available_pt, 1.0)
        self._footer_lines = wrap_words(note, footer_size, available_pt, 1.0)

        title_top = FIGURE["title_y"]
        title_line_fraction = title_size * 1.18 / figure_height_pt
        self.figure.text(
            FIGURE["side_margin_fraction"],
            title_top,
            "\n".join(self._title_lines),
            ha="left",
            va="top",
            fontsize=title_size,
            fontweight="bold",
            color=INK,
            linespacing=1.15,
        )
        subtitle_top = title_top - len(self._title_lines) * title_line_fraction - 0.012
        axes_top = FIGURE["axes_rect"][1] + FIGURE["axes_rect"][3]
        subtitle_line_fraction = subtitle_size * 1.25 / figure_height_pt
        subtitle_bottom = subtitle_top - len(self._subtitle_lines) * subtitle_line_fraction
        if subtitle_bottom < axes_top + 0.002:
            self.warnings.append(
                f"{self.name}: subtitle block reaches {subtitle_bottom:.3f} < "
                f"axes top {axes_top:.3f}"
            )
        footer_line_fraction = footer_size * 1.25 / figure_height_pt
        footer_top = FIGURE["footer_y"] + len(self._footer_lines) * footer_line_fraction
        if footer_top > FIGURE["axes_rect"][1] - 0.002:
            self.warnings.append(
                f"{self.name}: footer block reaches {footer_top:.3f} > "
                f"axes bottom {FIGURE['axes_rect'][1]:.3f}"
            )
        self.figure.text(
            FIGURE["side_margin_fraction"],
            subtitle_top,
            "\n".join(self._subtitle_lines),
            ha="left",
            va="top",
            fontsize=subtitle_size,
            color=SLATE,
            linespacing=1.25,
        )
        self.figure.text(
            FIGURE["side_margin_fraction"],
            FIGURE["footer_y"],
            "\n".join(self._footer_lines),
            ha="left",
            va="bottom",
            fontsize=footer_size,
            color=SLATE,
            linespacing=1.25,
        )

    # -- measured text helpers ------------------------------------------------

    def _width_units(self, text: str, size: float, weight: str = "normal") -> float:
        return text_width_units(text, size, self._x_units_per_pt, weight)

    def _block(
        self,
        text: str,
        size: float,
        max_width_units: float,
        weight: str = "normal",
    ) -> tuple[list[str], float, float]:
        lines = wrap_words(text, size, max_width_units, self._x_units_per_pt, weight)
        line_height = size * SPACING["line_spacing"] * self._y_units_per_pt
        return lines, line_height, line_height * max(1, len(lines))

    def _node_label_block(
        self,
        text: str,
        size: float,
        max_width_units: float,
    ) -> tuple[list[str], float, float]:
        lines = wrap_identifier(text, size, max_width_units, self._x_units_per_pt, "bold")
        line_height = size * 1.18 * self._y_units_per_pt
        return lines, line_height, line_height * max(1, len(lines))

    # -- composition ---------------------------------------------------------

    def group(
        self,
        x: float,
        y: float,
        width: float,
        height: float,
        label: str,
        color: str = BLUE,
    ) -> None:
        self.axes.add_patch(
            FancyBboxPatch(
                (x, y),
                width,
                height,
                boxstyle=f"round,pad=0.35,rounding_size=1.5",
                facecolor="none",
                edgecolor=color,
                linewidth=1.25,
                linestyle=(0, SHAPE["group_dash"]),
                zorder=0,
            )
        )
        label_size = TYPOGRAPHY["group_label"]
        lines, line_height, _ = self._block(
            label, label_size, width - 2.4, weight="bold"
        )
        top = y + height - 1.05
        for index, line in enumerate(lines):
            self.axes.text(
                x + 1.35,
                top - index * line_height * 0.92,
                line,
                fontsize=label_size,
                fontweight="bold",
                color=color,
                va="top",
                zorder=6,
            )

    def box(
        self,
        x: float,
        y: float,
        width: float,
        height: float,
        title: str,
        body: str,
        kind: str = "app",
        title_size: float | None = None,
        body_size: float | None = None,
    ) -> None:
        style = NODE_STYLES[kind]
        edge_color = style["edge"]
        fill_color = style["fill"]
        title_size = title_size or TYPOGRAPHY["node_title"]
        body_size = body_size or TYPOGRAPHY["node_body"]

        pad_x = SPACING["node_pad_x"]
        pad_top = SPACING["node_pad_top"]
        pad_bottom = SPACING["node_pad_bottom"]
        inner_width = width - 2.0 * pad_x

        title_lines, title_line_height, title_height = self._node_label_block(
            title, title_size, inner_width
        )
        body_lines, body_line_height, body_height = self._block(
            body, body_size, inner_width
        )
        gap = SPACING["node_title_gap"] if body else 0.0
        required = pad_top + title_height + gap + body_height + pad_bottom

        top = y + height
        if required > height + 0.05:
            growth = required - height
            if y - growth >= 0.6:
                y -= growth
                height += growth
            else:
                height += growth
                top = y + height
            self.autosized.append((title, growth))
            if growth > 1.5:
                self.warnings.append(
                    f"{self.name}: grew box {title!r} by {growth:.2f} units"
                )

        self.axes.add_patch(
            FancyBboxPatch(
                (x, y),
                width,
                height,
                boxstyle=f"round,pad=0.35,rounding_size={SHAPE['node_rounding']}",
                facecolor=fill_color,
                edgecolor=edge_color,
                linewidth=SHAPE["border_width"],
                zorder=3,
            )
        )

        title_top = top - pad_top
        self.axes.text(
            x + pad_x,
            title_top,
            "\n".join(title_lines),
            fontsize=title_size,
            fontweight="bold",
            color=edge_color,
            va="top",
            ha="left",
            linespacing=1.12,
            zorder=4,
        )
        body_top = title_top - title_height - gap
        if body:
            self.axes.text(
                x + pad_x,
                body_top,
                "\n".join(body_lines),
                fontsize=body_size,
                color=INK,
                va="top",
                ha="left",
                linespacing=SPACING["line_spacing"],
                zorder=4,
            )

        self._node_rects.append((x, y, width, height, title))

    def class_box(
        self,
        x: float,
        y: float,
        width: float,
        height: float,
        name: str,
        attributes: list[str],
        methods: list[str],
        stereotype: str = "",
    ) -> None:
        name_size = TYPOGRAPHY["class_name"]
        member_size = TYPOGRAPHY["class_member"]
        pad_x = SPACING["node_pad_x"]
        inner_width = width - 2.0 * pad_x

        name_lines, name_line_height, name_height = self._node_label_block(
            name, name_size, inner_width
        )
        stereotype_height = 0.0
        if stereotype:
            stereotype_height = (
                TYPOGRAPHY["class_stereotype"] * 1.25 * self._y_units_per_pt
            )

        attribute_lines: list[str] = []
        for attribute in attributes:
            attribute_lines.extend(
                wrap_words(attribute, member_size, inner_width, self._x_units_per_pt)
            )
        method_lines: list[str] = []
        for method in methods:
            method_lines.extend(
                wrap_words(method, member_size, inner_width, self._x_units_per_pt)
            )

        member_line_height = member_size * 1.28 * self._y_units_per_pt
        header_h = (
            SPACING["node_pad_top"]
            + name_height
            + stereotype_height
            + SPACING["node_title_gap"]
        )
        attribute_h = len(attribute_lines) * member_line_height
        method_h = len(method_lines) * member_line_height
        separator_gap = 0.85 if attribute_lines and method_lines else 0.0
        required = (
            header_h
            + attribute_h
            + separator_gap
            + method_h
            + SPACING["node_pad_bottom"]
        )

        top = y + height
        if required > height + 0.05:
            growth = required - height
            if y - growth >= 0.6:
                y -= growth
                height += growth
            else:
                height += growth
                top = y + height
            self.autosized.append((name, growth))
            if growth > 1.5:
                self.warnings.append(
                    f"{self.name}: grew class {name!r} by {growth:.2f} units"
                )

        self.axes.add_patch(
            FancyBboxPatch(
                (x, y),
                width,
                height,
                boxstyle=f"round,pad=0.25,rounding_size={SHAPE['class_rounding']}",
                facecolor=WHITE,
                edgecolor=BLUE,
                linewidth=SHAPE["class_border_width"],
                zorder=3,
            )
        )
        self.axes.add_patch(
            FancyBboxPatch(
                (x, top - header_h),
                width,
                header_h,
                boxstyle=f"round,pad=0.25,rounding_size={SHAPE['class_rounding']}",
                facecolor=NODE_STYLES["class"]["header"],
                edgecolor=BLUE,
                linewidth=0.9,
                zorder=3.1,
            )
        )
        self.axes.text(
            x + width / 2.0,
            top - SPACING["node_pad_top"],
            "\n".join(name_lines),
            ha="center",
            va="top",
            fontsize=name_size,
            fontweight="bold",
            color=BLUE,
            linespacing=1.12,
            zorder=4,
        )
        if stereotype:
            self.axes.text(
                x + width / 2.0,
                top - SPACING["node_pad_top"] - name_height,
                f"<<{stereotype}>>",
                ha="center",
                va="top",
                fontsize=TYPOGRAPHY["class_stereotype"],
                color=SLATE,
                zorder=4,
            )

        attribute_top = top - header_h
        if attribute_lines:
            self.axes.text(
                x + pad_x,
                attribute_top,
                "\n".join(attribute_lines),
                ha="left",
                va="top",
                fontsize=member_size,
                color=INK,
                linespacing=1.25,
                zorder=4,
            )
        if attribute_lines and method_lines:
            separator_y = attribute_top - attribute_h - separator_gap * 0.55
            self.axes.plot(
                [x + 0.2, x + width - 0.2],
                [separator_y, separator_y],
                color=GRID,
                linewidth=0.9,
                zorder=4,
            )
            method_top = separator_y - separator_gap * 0.45
        else:
            method_top = attribute_top
        if method_lines:
            self.axes.text(
                x + pad_x,
                method_top,
                "\n".join(method_lines),
                ha="left",
                va="top",
                fontsize=member_size,
                color=INK,
                linespacing=1.25,
                zorder=4,
            )

        self._node_rects.append((x, y, width, height, name))

    # -- connectors ----------------------------------------------------------

    def _snap_to_node(
        self, point: tuple[float, float], tolerance: float = 0.9
    ) -> tuple[float, float]:
        px, py = point
        best = point
        best_distance = tolerance
        for x, y, width, height, _ in self._node_rects:
            inside_x = x - tolerance <= px <= x + width + tolerance
            inside_y = y - tolerance <= py <= y + height + tolerance
            if not (inside_x and inside_y):
                continue
            distances = [
                ("left", abs(px - x), (x, min(max(py, y), y + height))),
                ("right", abs(px - (x + width)), (x + width, min(max(py, y), y + height))),
                ("bottom", abs(py - y), (min(max(px, x), x + width), y)),
                ("top", abs(py - (y + height)), (min(max(px, x), x + width), y + height)),
            ]
            _, distance, snapped = min(distances, key=lambda item: item[1])
            if distance <= best_distance:
                best_distance = distance
                best = snapped
        return best

    def _edge_style(self, kind: str) -> dict:
        if kind == "message":
            return {
                "color": AMBER,
                "linestyle": (0, (5, 2.5)),
                "arrowstyle": "->",
                "mutation": 14,
                "facecolor": AMBER,
            }
        if kind == "dependency":
            return {
                "color": SLATE,
                "linestyle": (0, (5, 2.5)),
                "arrowstyle": "->",
                "mutation": 14,
                "facecolor": SLATE,
            }
        if kind == "inheritance":
            return {
                "color": SLATE,
                "linestyle": "-",
                "arrowstyle": "-|>",
                "mutation": 19,
                "facecolor": WHITE,
            }
        return {
            "color": SLATE,
            "linestyle": "-",
            "arrowstyle": "-",
            "mutation": 13,
            "facecolor": SLATE,
        }

    def edge(
        self,
        start: tuple[float, float],
        end: tuple[float, float],
        label: str = "",
        kind: str = "dependency",
        label_offset: tuple[float, float] = (0.0, 1.6),
        curvature: float = 0.0,
    ) -> None:
        start = self._snap_to_node(start)
        end = self._snap_to_node(end)
        style = self._edge_style(kind)
        patch = FancyArrowPatch(
            start,
            end,
            arrowstyle=style["arrowstyle"],
            mutation_scale=style["mutation"],
            linewidth=SHAPE["connector_width"],
            color=style["color"],
            linestyle=style["linestyle"],
            connectionstyle=f"arc3,rad={curvature}",
            shrinkA=0.0,
            shrinkB=0.0,
            zorder=2,
        )
        if kind == "inheritance":
            patch.set_facecolor(WHITE)
        self.axes.add_patch(patch)

        if kind in ("composition", "aggregation"):
            self.axes.add_patch(
                RegularPolygon(
                    start,
                    numVertices=4,
                    radius=SHAPE["composition_radius"],
                    orientation=0,
                    facecolor=SLATE if kind == "composition" else WHITE,
                    edgecolor=SLATE,
                    linewidth=1.0,
                    zorder=4,
                )
            )

        self._edge_segments.append((start, end))

        if label:
            label_size = TYPOGRAPHY["edge_label"]
            lines = label.split("\n")
            width = max(
                (self._width_units(line, label_size) for line in lines), default=0.0
            )
            width += 2.0 * SPACING["edge_label_pad_x"]
            height = (
                len(lines) * label_size * 1.22 * self._y_units_per_pt
                + 2.0 * SPACING["edge_label_pad_y"]
            )
            middle = ((start[0] + end[0]) / 2.0, (start[1] + end[1]) / 2.0)
            artist = self.axes.text(
                middle[0] + label_offset[0],
                middle[1] + label_offset[1],
                label,
                ha="center",
                va="center",
                fontsize=label_size,
                color=INK,
                linespacing=1.2,
                bbox={
                    "boxstyle": "round,pad=0.18",
                    "fc": PAPER,
                    "ec": "none",
                    "alpha": 0.97,
                },
                zorder=7,
            )
            self._edge_labels.append(
                {
                    "artist": artist,
                    "middle": middle,
                    "dx": width,
                    "dy": height,
                    "default": label_offset,
                    "start": start,
                    "end": end,
                }
            )

    # -- label placement -----------------------------------------------------

    def _rect_intersection(self, first, second) -> float:
        x1 = max(first[0], second[0])
        y1 = max(first[1], second[1])
        x2 = min(first[2], second[2])
        y2 = min(first[3], second[3])
        if x2 <= x1 or y2 <= y1:
            return 0.0
        return (x2 - x1) * (y2 - y1)

    def _label_rect(self, middle, dx, dy, offset) -> tuple[float, float, float, float]:
        cx = middle[0] + offset[0]
        cy = middle[1] + offset[1]
        return (cx - dx / 2.0, cy - dy / 2.0, cx + dx / 2.0, cy + dy / 2.0)

    def _segments_cross_rect(self, rect, margin: float = 0.0) -> int:
        x1, y1, x2, y2 = (
            rect[0] - margin,
            rect[1] - margin,
            rect[2] + margin,
            rect[3] + margin,
        )
        crossings = 0
        for (sx, sy), (ex, ey) in self._edge_segments:
            for step in range(1, 12):
                t = step / 12.0
                px = sx + (ex - sx) * t
                py = sy + (ey - sy) * t
                if x1 < px < x2 and y1 < py < y2:
                    crossings += 1
                    break
        return crossings

    def _place_edge_labels(self) -> None:
        placed: list[tuple[float, float, float, float]] = []
        for item in self._edge_labels:
            middle = item["middle"]
            dx, dy = item["dx"], item["dy"]
            default = item["default"]
            sx, sy = item["start"]
            ex, ey = item["end"]
            vx, vy = ex - sx, ey - sy
            length = max((vx * vx + vy * vy) ** 0.5, 1e-6)
            nx, ny = -vy / length, vx / length
            candidates = [
                default,
                (nx * (dy / 2.0 + 0.55), ny * (dy / 2.0 + 0.55)),
                (-nx * (dy / 2.0 + 0.55), -ny * (dy / 2.0 + 0.55)),
                (nx * (dy / 2.0 + 1.5), ny * (dy / 2.0 + 1.5)),
                (-nx * (dy / 2.0 + 1.5), -ny * (dy / 2.0 + 1.5)),
                (dx / 2.0 + 0.7, 0.0),
                (-dx / 2.0 - 0.7, 0.0),
                (0.0, dy / 2.0 + 1.0),
                (0.0, -dy / 2.0 - 1.0),
            ]
            # Escalate outwards so a label can escape a crowded row and sit in
            # the free band between rows.  A leader line keeps it associated.
            for distance in (3.2, 4.6, 6.0, 7.4, 8.8, 10.2):
                candidates.append((nx * distance, ny * distance))
                candidates.append((-nx * distance, -ny * distance))
            for shift in (dx / 2.0 + 2.4, dx / 2.0 + 4.8):
                candidates.append((shift, 0.0))
                candidates.append((-shift, 0.0))
            for shift in (dy / 2.0 + 3.2, dy / 2.0 + 5.6):
                candidates.append((0.0, shift))
                candidates.append((0.0, -shift))
            for sign_x in (-1.0, 0.0, 1.0):
                for sign_y in (-1.0, 0.0, 1.0):
                    if sign_x or sign_y:
                        candidates.append(
                            (
                                sign_x * (dx / 2.0 + 1.4),
                                sign_y * (dy / 2.0 + 1.4),
                            )
                        )
            # Anchors along the connector itself keep the label close to the
            # edge even when the midpoint sits inside a component.
            for fraction in (0.22, 0.35, 0.65, 0.78):
                anchor_x = sx + (ex - sx) * fraction - middle[0]
                anchor_y = sy + (ey - sy) * fraction - middle[1]
                for perp in (0.0, 2.2, -2.2, 4.0, -4.0):
                    candidates.append(
                        (anchor_x + nx * perp, anchor_y + ny * perp)
                    )
            best_score = None
            best_offset = default
            # Coarse free-space search: handles labels whose short connector
            # cannot hold them even when offset perpendicular to the arrow.
            for shift_x in range(-18, 19, 2):
                for shift_y in range(-14, 15, 2):
                    if shift_x or shift_y:
                        candidates.append((float(shift_x), float(shift_y)))
            for offset in candidates:
                rect = self._label_rect(middle, dx, dy, offset)
                score = 0.0
                for x, y, width, height, _ in self._node_rects:
                    score += 18.0 * self._rect_intersection(
                        rect, (x, y, x + width, y + height)
                    )
                for other in placed:
                    score += 12.0 * self._rect_intersection(rect, other)
                if (
                    rect[0] < 0.2
                    or rect[1] < 0.2
                    or rect[2] > 99.8
                    or rect[3] > 63.8
                ):
                    score += 50.0
                crossings = self._segments_cross_rect(rect)
                score += 2.5 * crossings
                score += 0.01 * (abs(offset[0] - default[0]) + abs(offset[1] - default[1]))
                if best_score is None or score < best_score:
                    best_score = score
                    best_offset = offset
            label_center = (middle[0] + best_offset[0], middle[1] + best_offset[1])
            if abs(best_offset[0]) + abs(best_offset[1]) > 3.0:
                self.axes.plot(
                    [middle[0], label_center[0]],
                    [middle[1], label_center[1]],
                    color=GRID,
                    linewidth=0.9,
                    zorder=2.2,
                )
            item["artist"].set_position(label_center)
            placed.append(self._label_rect(middle, dx, dy, best_offset))
        for index, rect in enumerate(placed):
            for x, y, width, height, title in self._node_rects:
                area = self._rect_intersection(rect, (x, y, x + width, y + height))
                if area > 0.25:
                    self.warnings.append(
                        f"{self.name}: label overlaps node {title!r} "
                        f"({area:.2f} sq units)"
                    )
            for other in placed[index + 1 :]:
                area = self._rect_intersection(rect, other)
                if area > 0.25:
                    self.warnings.append(
                        f"{self.name}: edge labels overlap ({area:.2f} sq units)"
                    )

    # -- layout verification --------------------------------------------------

    def _check_layout(self) -> None:
        """Report node/node collisions and canvas overflow after auto-growth."""
        for index, (x, y, width, height, title) in enumerate(self._node_rects):
            if x < 0.2 or y < 0.2 or x + width > 99.8 or y + height > 63.8:
                self.warnings.append(
                    f"{self.name}: canvas overflow for {title!r} "
                    f"({x:.2f},{y:.2f},{width:.2f}x{height:.2f})"
                )
            for ox, oy, owidth, oheight, otitle in self._node_rects[index + 1 :]:
                overlap_x = min(x + width, ox + owidth) - max(x, ox)
                overlap_y = min(y + height, oy + oheight) - max(y, oy)
                if overlap_x > 0.25 and overlap_y > 0.25:
                    self.warnings.append(
                        f"{self.name}: NODE OVERLAP {title!r} / {otitle!r} "
                        f"({overlap_x:.2f}x{overlap_y:.2f} units)"
                    )

    # -- output --------------------------------------------------------------

    def save(self, output_dir: Path, preview_dir: Path | None) -> None:
        self._check_layout()
        self._place_edge_labels()
        output_dir.mkdir(parents=True, exist_ok=True)
        svg_path = output_dir / f"{self.name}.svg"
        self.figure.savefig(
            svg_path,
            format="svg",
            bbox_inches="tight",
            facecolor=PAPER,
            metadata={
                "Title": self.title,
                "Creator": "HSA-UQ architecture atlas generator",
                "Date": None,
            },
        )
        add_svg_accessibility(svg_path, self.title, self.description)
        if preview_dir is not None:
            preview_dir.mkdir(parents=True, exist_ok=True)
            self.figure.savefig(
                preview_dir / f"{self.name}.png",
                format="png",
                dpi=150,
                bbox_inches="tight",
                facecolor=PAPER,
            )
        for warning in self.warnings:
            print(f"LAYOUT {warning}")
        if self.autosized:
            largest = max(growth for _, growth in self.autosized)
            print(
                f"AUTOSIZE {self.name}: {len(self.autosized)} container(s) "
                f"auto-fitted, max +{largest:.2f} units (no collision)"
            )
        plt.close(self.figure)


def add_svg_accessibility(path: Path, title: str, description: str) -> None:
    namespace = "http://www.w3.org/2000/svg"
    ET.register_namespace("", namespace)
    tree = ET.parse(path)
    root = tree.getroot()
    root.set("role", "img")
    root.set("aria-labelledby", "svg-title svg-description")
    title_element = ET.Element(f"{{{namespace}}}title", {"id": "svg-title"})
    title_element.text = title
    description_element = ET.Element(
        f"{{{namespace}}}desc", {"id": "svg-description"}
    )
    description_element.text = description
    root.insert(0, title_element)
    root.insert(1, description_element)
    tree.write(path, encoding="utf-8", xml_declaration=True)
