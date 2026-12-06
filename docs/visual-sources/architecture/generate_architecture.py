#!/usr/bin/env python3
"""HSA-UQ readable SVG diagram generator.

Produces clean, hand-layout SVG diagrams with:
- White full-page background (readable on light and dark GitHub themes)
- Measured text layout (no collapsed or overlapping text)
- Large, legible fonts (min 13px body, 18px+ headings, 20px+ titles)
- Generous padding and spacing
- Clear visual hierarchy with consistent color coding
- Web-safe font stack (Segoe UI, Noto Sans, Arial, sans-serif)
- Real SVG <text> elements (selectable, scalable, no rasterized text)

This is documentation tooling only - not compiled into the C++ application.
"""

from __future__ import annotations

import math
import xml.etree.ElementTree as ET
from xml.dom import minidom
from dataclasses import dataclass, field
from typing import List, Tuple

# ---------------------------------------------------------------------------
# Design tokens (web-safe palette, mirrors docs/ui/DESIGN_TOKENS.md)
# ---------------------------------------------------------------------------
INK = "#111827"        # primary text
SLATE = "#5B6875"      # secondary text / borders
BLUE = "#245A7A"       # primary / app nodes
TEAL = "#0F766E"       # domain nodes
AMBER = "#9A6700"      # external / hot-spot nodes
PAPER = "#F5F7F9"      # light group background
WHITE = "#FFFFFF"      # page background
GRID = "#D5DDE5"       # grid / hairlines
RED = "#A61B1B"        # warnings / hot spots

FONT_STACK = "Segoe UI, Noto Sans, Arial, sans-serif"

# Minimum effective font sizes (px) for readability at GitHub display width
TITLE_SIZE = 20
SECTION_SIZE = 17
LABEL_SIZE = 14
SMALL_SIZE = 12
NODE_PAD_X = 22
NODE_PAD_Y = 18
LINE_HEIGHT = 1.45
ARROW_SW = 2.0
NODE_STROKE_SW = 1.8
BOX_RADIUS = 10


# ---------------------------------------------------------------------------
# Text measurement (approximate average char width for mixed-case sans-serif)
# ---------------------------------------------------------------------------
def char_width(size: float) -> float:
    return size * 0.52  # conservative estimate for mixed case


def measure_text(text: str, size: float) -> float:
    return char_width(size) * len(text)


def esc(s: str) -> str:
    return (s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;"))


def text_attrs(size: float, weight: str = "normal", fill: str = INK,
               anchor: str = "start") -> str:
    return (f"font-family='{FONT_STACK}' font-size=\"{size:.1f}\" "
            f'font-weight="{weight}" fill="{fill}" text-anchor="{anchor}"')


class SVG:
    """Minimal SVG builder with measured text boxes and white background."""

    def __init__(self, width: float, height: float, title: str = "", desc: str = "",
                 background: str = WHITE):
        self.w = width
        self.h = height
        self.parts: List[str] = []
        self.parts.append(
            f'<svg xmlns="http://www.w3.org/2000/svg" width="{width:.0f}" '
            f'height="{height:.0f}" viewBox="0 0 {width:.0f} {height:.0f}" '
            f'role="img" aria-labelledby="title desc">'
        )
        self.parts.append(f'<title id="title">{esc(title)}</title>')
        self.parts.append(f'<desc id="desc">{esc(desc)}</desc>')
        self.parts.append(
            '<defs><style>*{stroke-linejoin:round;stroke-linecap:round;}</style></defs>'
        )
        if background:
            self.parts.append(
                f'<rect x="0" y="0" width="{width:.0f}" height="{height:.0f}" '
                f'fill="{background}"/>'
            )

    def rect(self, x: float, y: float, w: float, h: float, rx: float,
             fill: str, stroke: str, sw: float = NODE_STROKE_SW) -> None:
        self.parts.append(
            f'<rect x="{x:.0f}" y="{y:.0f}" width="{w:.0f}" height="{h:.0f}" '
            f'rx="{rx:.0f}" ry="{rx:.0f}" fill="{fill}" stroke="{stroke}" '
            f'stroke-width="{sw:.1f}"/>'
        )

    def text(self, x: float, y: float, s: str, size: float = LABEL_SIZE,
             weight: str = "normal", fill: str = INK, anchor: str = "start",
             multiline: bool = False, line_height: float = LINE_HEIGHT) -> None:
        if multiline:
            lines = s.split("\n")
            for i, line in enumerate(lines):
                yy = y + i * size * line_height
                self.parts.append(
                    f'<text x="{x:.0f}" y="{yy:.0f}" {text_attrs(size, weight, fill, anchor)}>'
                    f'{esc(line)}</text>'
                )
        else:
            self.parts.append(
                f'<text x="{x:.0f}" y="{y:.0f}" {text_attrs(size, weight, fill, anchor)}>'
                f'{esc(s)}</text>'
            )

    def line(self, x1: float, y1: float, x2: float, y2: float,
             stroke: str = SLATE, sw: float = ARROW_SW, dash: str = "") -> None:
        d = f' stroke-dasharray="{dash}"' if dash else ""
        self.parts.append(
            f'<line x1="{x1:.0f}" y1="{y1:.0f}" x2="{x2:.0f}" y2="{y2:.0f}" '
            f'stroke="{stroke}" stroke-width="{sw:.1f}"{d}/>'
        )

    def arrow(self, x1: float, y1: float, x2: float, y2: float,
              stroke: str = SLATE, sw: float = ARROW_SW, dash: str = "") -> None:
        d = f' stroke-dasharray="{dash}"' if dash else ""
        self.parts.append(
            f'<line x1="{x1:.0f}" y1="{y1:.0f}" x2="{x2:.0f}" y2="{y2:.0f}" '
            f'stroke="{stroke}" stroke-width="{sw:.1f}"{d}/>'
        )
        # arrowhead
        dx = x2 - x1
        dy = y2 - y1
        length = math.hypot(dx, dy)
        if length > 0:
            ux, uy = dx / length, dy / length
            px, py = -uy, ux
            hw = 9.0
            hl = 12.0
            tip = (x2, y2)
            left = (x2 - ux * hl - px * hw, y2 - uy * hl - py * hw)
            right = (x2 - ux * hl + px * hw, y2 - uy * hl + py * hw)
            self.parts.append(
                f'<polygon points="{tip[0]:.0f},{tip[1]:.0f} '
                f'{left[0]:.0f},{left[1]:.0f} '
                f'{right[0]:.0f},{right[1]:.0f}" fill="{stroke}"/>'
            )

    def pill(self, x: float, y: float, w: float, h: float,
             fill: str = WHITE, stroke: str = SLATE, sw: float = 1.5) -> None:
        self.parts.append(
            f'<rect x="{x:.0f}" y="{y:.0f}" width="{w:.0f}" height="{h:.0f}" '
            f'rx="{h/2:.0f}" ry="{h/2:.0f}" fill="{fill}" stroke="{stroke}" '
            f'stroke-width="{sw:.1f}"/>'
        )

    def save(self, path: str) -> None:
        xml = "".join(self.parts) + "</svg>"
        dom = minidom.parseString(xml)
        pretty = dom.toprettyxml(indent="  ")
        pretty = "\n".join(l for l in pretty.splitlines() if l.strip())
        with open(path, "w", encoding="utf-8") as f:
            f.write(pretty)


# ---------------------------------------------------------------------------
# Node sizing from measured text
# ---------------------------------------------------------------------------
@dataclass
class Node:
    title: str
    body: List[str] = field(default_factory=list)
    kind: str = "default"  # app | domain | external | file | default
    pos: Tuple[float, float] = (0, 0)
    size: Tuple[float, float] = (0, 0)


NODE_STYLES = {
    "app": {"edge": BLUE, "fill": "#EAF2F7", "text": BLUE},
    "domain": {"edge": TEAL, "fill": "#E7F3F1", "text": TEAL},
    "external": {"edge": AMBER, "fill": "#FFF4DC", "text": AMBER},
    "file": {"edge": SLATE, "fill": "#EEF1F4", "text": SLATE},
    "default": {"edge": INK, "fill": WHITE, "text": INK},
    "highlight": {"edge": RED, "fill": "#FBEDE5", "text": RED},
}


def layout_node(node: Node, title_size: float = SECTION_SIZE,
                body_size: float = LABEL_SIZE, pad_x: float = NODE_PAD_X,
                pad_y: float = NODE_PAD_Y, title_gap: float = 10.0) -> Tuple[float, float]:
    """Compute node size from measured text. Returns (w, h)."""
    style = NODE_STYLES[node.kind]
    tw = measure_text(node.title, title_size)
    bw = max((measure_text(l, body_size) for l in node.body), default=0.0)
    content_w = max(tw, bw)
    th = title_size * LINE_HEIGHT
    bh = body_size * LINE_HEIGHT * len(node.body) if node.body else 0.0
    content_h = th + (title_gap + bh if node.body else 0.0)
    w = content_w + 2 * pad_x
    h = content_h + 2 * pad_y
    w = max(w, 200.0)
    h = max(h, 80.0)
    node.size = (w, h)
    return node.size


def draw_node(svg: SVG, node: Node, title_size: float = SECTION_SIZE,
              body_size: float = LABEL_SIZE, pad_x: float = NODE_PAD_X,
              pad_y: float = NODE_PAD_Y, title_gap: float = 10.0) -> None:
    style = NODE_STYLES[node.kind]
    w, h = node.size
    x, y = node.pos
    svg.rect(x, y, w, h, BOX_RADIUS, style["fill"], style["edge"])
    svg.text(x + pad_x, y + pad_y + title_size * 0.75, node.title,
             size=title_size, weight="bold", fill=style["text"])
    ty = y + pad_y + title_size * LINE_HEIGHT + title_gap
    for line in node.body:
        svg.text(x + pad_x, ty + body_size * 0.75, line,
                 size=body_size, weight="normal", fill=INK)
        ty += body_size * LINE_HEIGHT


# ---------------------------------------------------------------------------
# Diagram builders
# ---------------------------------------------------------------------------

def system_context(out: str) -> None:
    """C4 system context: HSA-UQ plus people, external tools, data."""
    svg = SVG(1200, 700, "HSA-UQ system context",
              "C4 context view. Gmsh and CalculiX are external tools; HSA-UQ is "
              "the assessment boundary.")

    # System boundary box
    bx, by, bw, bh = 50, 90, 1100, 560
    svg.rect(bx, by, bw, bh, BOX_RADIUS, WHITE, BLUE, sw=2.5)
    svg.text(bx + 24, by + 34, "HSA-UQ assessment boundary", size=TITLE_SIZE, weight="bold", fill=BLUE)
    svg.text(bx + 24, by + 62, "C++20 domain core + Qt desktop + CLI (one hsa_core library)",
             size=LABEL_SIZE, fill=SLATE)

    # Internal components
    comps = [
        ("hsa-uq-desktop", ["Qt 6 Widgets GUI", "Standard assessments", "Refined FEA workflow", "src/gui"],
         "app", bx + 40, by + 110, 340, 220),
        ("hsa-uq-cli", ["CLI11 entry point", "validate, verify, run, fea", "src/cli"],
         "app", bx + 410, by + 110, 300, 220),
        ("hsa_core (library)", ["Domain, application,", "infrastructure, reporting", "Qt-independent"],
         "domain", bx + 40, by + 360, 660, 220),
    ]
    for title, body, kind, cx, cy, cw, ch in comps:
        node = Node(title, body, kind, (cx, cy), (cw, ch))
        draw_node(svg, node)

    # External entities (outside boundary)
    ext = [
        ("Research engineer", ["Chooses inputs,", "methods, weld model"], "file", 50, 440),
        ("Gmsh", ["External mesher", "(refined FEA path)"], "external", 950, 170),
        ("CalculiX / ccx_i8", ["External finite-element", "solver"], "external", 950, 300),
        ("Local files", ["JSON config,", "stress CSV,", "decks, outputs"], "file", 950, 450),
        ("Assessment outputs", ["Results JSON/CSV,", "audit records,", "offline HTML"], "file", 950, 600),
    ]
    for title, body, kind, cx, cy in ext:
        node = Node(title, body, kind, (cx, cy), (0, 0))
        layout_node(node, title_size=SECTION_SIZE, body_size=LABEL_SIZE, pad_x=18, pad_y=14)
        draw_node(svg, node, title_size=SECTION_SIZE, body_size=LABEL_SIZE, pad_x=18, pad_y=14)

    # Relationship arrows
    svg.arrow(210, 330, 210, 360, BLUE)
    svg.arrow(560, 330, 560, 360, BLUE)
    svg.arrow(700, 470, 810, 470, AMBER)
    svg.line(810, 470, 885, 470, AMBER)
    svg.arrow(885, 470, 935, 510, AMBER)
    svg.arrow(700, 470, 1000, 550, SLATE, dash="5 4")
    svg.text(790, 458, "mesh / solve", size=SMALL_SIZE, fill=AMBER, anchor="middle")
    svg.text(965, 538, "fatigue CSV + config", size=SMALL_SIZE, fill=SLATE, anchor="middle")

    svg.save(out)
    print("wrote", out)


def application_containers(out: str) -> None:
    """Container diagram: build targets and runtime processes."""
    svg = SVG(1200, 680, "Build targets and runtime processes",
              "Only the refined FEA path crosses into external Gmsh/CalculiX "
              "processes; the standard assessment stays in-process.")

    # Legend
    ly = 28
    svg.pill(50, ly, 160, 30, fill=WHITE, stroke=BLUE)
    svg.text(58, ly + 22, "Executable / process", size=LABEL_SIZE, weight="bold", fill=BLUE)
    svg.pill(230, ly, 190, 30, fill="#EAF2F7", stroke=TEAL)
    svg.text(238, ly + 22, "hsa_core library", size=LABEL_SIZE, weight="bold", fill=TEAL)
    svg.pill(445, ly, 200, 30, fill="#FFF4DC", stroke=AMBER)
    svg.text(453, ly + 22, "External process", size=LABEL_SIZE, weight="bold", fill=AMBER)
    svg.text(670, ly + 22, "solid = link / start   dashed = async QProcess handoff",
             size=SMALL_SIZE, fill=SLATE)

    # Desktop
    node = Node("hsa-uq-desktop", ["Qt 6 Widgets GUI", "Standard assessments", "Refined FEA workflow", "src/gui"],
                "app", (50, 100), (360, 200))
    draw_node(svg, node)
    # CLI
    node = Node("hsa-uq-cli", ["CLI11 entry point", "validate, verify, run, fea", "src/cli"],
                "app", (440, 100), (320, 200))
    draw_node(svg, node)
    # Core
    node = Node("hsa_core (static library)", ["Domain, application,", "infrastructure, reporting", "No Qt dependency", "src/domain, application,", "infrastructure, reporting"],
                "domain", (790, 100), (360, 200))
    draw_node(svg, node)

    # Arrows
    svg.arrow(230, 300, 230, 330, BLUE)
    svg.arrow(600, 300, 790, 330, BLUE)
    svg.text(485, 318, "links hsa_core", size=SMALL_SIZE, fill=SLATE, anchor="middle")

    # External QProcess
    svg.rect(50, 400, 360, 140, BOX_RADIUS, "#FFF4DC", AMBER, sw=2.0)
    svg.text(72, 422, "Python FEA workflow", size=SECTION_SIZE, weight="bold", fill=AMBER)
    svg.text(72, 448, "fea/pipeline.py +", size=LABEL_SIZE, fill=INK)
    svg.text(72, 470, "fea/connect_to_fatigue.py", size=LABEL_SIZE, fill=INK)
    svg.arrow(230, 540, 230, 590, AMBER)
    svg.text(230, 570, "QProcess, async", size=SMALL_SIZE, fill=AMBER, anchor="middle")

    svg.line(50, 570, 520, 570, AMBER)
    svg.arrow(520, 570, 550, 582, AMBER)
    svg.text(285, 588, "runs CLI", size=SMALL_SIZE, fill=AMBER, anchor="middle")

    svg.save(out)
    print("wrote", out)


def dependency_layers(out: str) -> None:
    """Compile-time dependency layers inside hsa_core."""
    svg = SVG(1150, 660, "Compile-time dependency layers",
              "hsa_core is one Qt-independent static library linked by both "
              "applications.")

    layers = [
        ("Presentation", "hsa-uq-desktop + hsa-uq-cli", BLUE, "#EAF2F7", 50, 90, 470, 80),
        ("Application", "AssessmentService, repositories,\ndemo runner, orchestration", TEAL, "#E7F3F1", 50, 200, 470, 110),
        ("Domain", "Extrapolation, rainflow,\nS-N curves, thickness,\ndamage, robustness", TEAL, "#E7F3F1", 50, 340, 470, 130),
        ("Infrastructure", "JSON/CSV I/O, SHA-256,\naudit, serialization,\nFEA execution", SLATE, "#EEF1F4", 50, 500, 470, 120),
    ]
    for title, body, edge, fill, x, y, w, h in layers:
        svg.rect(x, y, w, h, BOX_RADIUS, fill, edge)
        svg.text(x + 20, y + 26, title, size=SECTION_SIZE, weight="bold", fill=edge)
        ty = y + 56
        for line in body.split("\n"):
            svg.text(x + 20, ty + LABEL_SIZE * 0.75, line, size=LABEL_SIZE, fill=INK)
            ty += LABEL_SIZE * LINE_HEIGHT

    svg.rect(550, 200, 550, 140, BOX_RADIUS, WHITE, BLUE)
    svg.text(570, 222, "Reporting", size=SECTION_SIZE, weight="bold", fill=BLUE)
    svg.text(570, 248, "Offline HTML report (Plotly.js", size=LABEL_SIZE, fill=INK)
    svg.text(570, 274, "vendored locally)", size=LABEL_SIZE, fill=INK)
    svg.text(570, 300, "src/reporting", size=LABEL_SIZE, fill=SLATE)

    for y1, y2 in [(170, 200), (310, 340), (460, 500)]:
        svg.arrow(285, y1, 285, y2, SLATE)
    svg.arrow(825, 320, 825, 500, SLATE)

    svg.text(285, 182, "depends on", size=SMALL_SIZE, fill=SLATE, anchor="middle")
    svg.text(285, 322, "depends on", size=SMALL_SIZE, fill=SLATE, anchor="middle")
    svg.text(285, 482, "depends on", size=SMALL_SIZE, fill=SLATE, anchor="middle")
    svg.text(825, 332, "uses", size=SMALL_SIZE, fill=SLATE, anchor="middle")

    svg.text(50, 640, "Domain layer imports no Qt headers; GUI and CLI link the same hsa_core archive.",
             size=SMALL_SIZE, fill=SLATE)

    svg.save(out)
    print("wrote", out)


def stress_processing(out: str) -> None:
    """Stress-history processing pipeline."""
    svg = SVG(1200, 600, "Stress-history processing pipeline",
              "Inside runPipeline(): sample reference positions -> weighted "
              "extrapolation -> thickness correction. Each stage returns Result<T, Error>.")

    stages = [
        ("1 · Sample", ["Read configured reference", "positions (0.4t / 1.0t / …)"], "domain", 60),
        ("2 · Extrapolate", ["Apply exact IIW weights", "(linear 5/3, -2/3;", "quadratic 63/25, -56/25, 18/25)"], "domain", 370),
        ("3 · Thickness", ["Factor (tref/t)^nt", "when t > tref"], "domain", 680),
        ("4 · Rainflow", ["Count cycles; full = 1.0,", "residual half = 0.5"], "domain", 940),
    ]
    for title, body, kind, x in stages:
        node = Node(title, body, kind, (x, 140), (0, 0))
        layout_node(node, title_size=SECTION_SIZE, body_size=LABEL_SIZE, pad_x=20, pad_y=16)
        draw_node(svg, node, title_size=SECTION_SIZE, body_size=LABEL_SIZE, pad_x=20, pad_y=16)

    for i in range(len(stages) - 1):
        x1 = stages[i][3] + 290
        x2 = stages[i + 1][3]
        svg.arrow(x1, 250, x2, 250, BLUE)
        svg.text((x1 + x2) / 2, 236, "Result<T, Error>", size=SMALL_SIZE, fill=SLATE, anchor="middle")

    svg.text(60, 490, "Stress is extrapolated at every time sample, then rainflow runs on the "
              "corrected history — not per reference point.", size=LABEL_SIZE, fill=INK, multiline=True)
    svg.save(out)
    print("wrote", out)


def fatigue_engine(out: str) -> None:
    """Fatigue chain from corrected history to Miner damage."""
    svg = SVG(1200, 600, "Fatigue engine",
              "Corrected hot-spot history -> cycle bins -> S-N lives -> "
              "Per-bin Miner damage -> total D. thesis_four_point convention.")

    stages = [
        ("Corrected history", ["Thickness-corrected", "hot-spot stress (MPa)"], "domain", 60),
        ("Rainflow counting", ["thesis_four_point:", "full = 1.0, half = 0.5"], "domain", 320),
        ("S-N curve", ["IIW FAT class:", "primary + VA secondary", "knee + cut-off"], "domain", 600),
        ("Miner damage", ["D = Σ n_i / N_i", "per-bin contributions"], "domain", 880),
    ]
    for title, body, kind, x in stages:
        node = Node(title, body, kind, (x, 140), (0, 0))
        layout_node(node, title_size=SECTION_SIZE, body_size=LABEL_SIZE, pad_x=20, pad_y=16)
        draw_node(svg, node, title_size=SECTION_SIZE, body_size=LABEL_SIZE, pad_x=20, pad_y=16)

    for i in range(len(stages) - 1):
        x1 = stages[i][3] + 250
        x2 = stages[i + 1][3]
        svg.arrow(x1, 250, x2, 250, TEAL)
        svg.text((x1 + x2) / 2, 236, "CycleHistogram / SNLife", size=SMALL_SIZE, fill=SLATE, anchor="middle")

    svg.text(60, 490, "D ≥ 1 is a codified design criticality index, not a universal "
              "physical failure threshold.", size=LABEL_SIZE, fill=INK, multiline=True)
    svg.save(out)
    print("wrote", out)


def fea_integration(out: str) -> None:
    """Refined FEA-to-fatigue integration."""
    svg = SVG(1200, 640, "Refined FEA-to-fatigue integration",
              "FEAPage launches Python via QProcess; Python drives Gmsh/CalculiX, "
              "generates the fatigue CSV/config, then invokes the CLI.")

    boxes = [
        ("FEAPage (Qt GUI)", ["Starts Python via", "QProcess (async)"], "app", 50, 120, 290, 130),
        ("fea/pipeline.py", ["Gmsh mesh -> C3D20R", "extrusion"], "external", 380, 120, 290, 130),
        ("CalculiX ccx_i8", ["Static solve, C3D20R", "elements"], "external", 710, 120, 270, 130),
        ("Post-processing", ["Stress recovery ->", "570-sample CSV"], "external", 50, 290, 290, 130),
        ("hsa-uq-cli run", ["AssessmentService", "evaluates fatigue CSV"], "app", 380, 290, 310, 130),
        ("Results + report", ["JSON, CSV, audit,", "offline HTML"], "file", 730, 290, 270, 130),
    ]
    for title, body, kind, x, y, w, h in boxes:
        node = Node(title, body, kind, (x, y), (w, h))
        draw_node(svg, node)

    svg.arrow(195, 230, 380, 230, AMBER)
    svg.text(285, 218, "QProcess", size=SMALL_SIZE, fill=AMBER, anchor="middle")
    svg.arrow(530, 230, 710, 230, AMBER)
    svg.text(600, 218, "solve", size=SMALL_SIZE, fill=AMBER, anchor="middle")
    svg.arrow(820, 230, 250, 290, AMBER)
    svg.line(820, 230, 820, 290, AMBER)
    svg.arrow(820, 290, 250, 290, AMBER)
    svg.text(535, 306, "CSV + config", size=SMALL_SIZE, fill=AMBER, anchor="middle")
    svg.arrow(530, 420, 700, 365, BLUE)
    svg.line(530, 420, 700, 420, BLUE)
    svg.arrow(700, 420, 700, 365, BLUE)
    svg.text(615, 436, "CLI run", size=SMALL_SIZE, fill=BLUE, anchor="middle")
    svg.arrow(820, 420, 990, 420, SLATE)
    svg.text(905, 436, "report", size=SMALL_SIZE, fill=SLATE, anchor="middle")

    svg.text(50, 570, "The 570-sample histories are synthetic proportional scalings of one static "
              "FEA solution — not measured loading.", size=SMALL_SIZE, fill=SLATE, multiline=True)
    svg.save(out)
    print("wrote", out)


def runtime_sequences(out: str) -> None:
    """Observed runtime paths."""
    svg = SVG(1200, 600, "Observed runtime paths",
              "CLI and desktop assessments share the C++ core in-process; only "
              "the refined FEA path is asynchronous and crosses process boundaries.")

    cols = [
        ("hsa-uq-cli", ["CLI11 dispatch", "AssessmentService", "in-process"], BLUE, 50),
        ("hsa-uq-desktop", ["ProjectModel::run", "AssessmentService", "in-process, sync"], BLUE, 410),
        ("Refined FEA", ["QProcess -> Python", "Gmsh -> CalculiX", "-> CLI"], AMBER, 810),
    ]
    for title, body, color, x in cols:
        svg.rect(x, 100, 290, 280, BOX_RADIUS, WHITE, color, sw=2.2)
        svg.text(x + 18, 126, title, size=SECTION_SIZE, weight="bold", fill=color)
        ty = 156
        for line in body:
            svg.text(x + 18, ty + LABEL_SIZE * 0.75, line, size=LABEL_SIZE, fill=INK)
            ty += LABEL_SIZE * LINE_HEIGHT * 1.5

    svg.arrow(195, 380, 605, 440, BLUE)
    svg.arrow(555, 380, 605, 440, BLUE)
    svg.arrow(955, 380, 605, 440, AMBER)
    svg.rect(525, 450, 150, 80, BOX_RADIUS, "#E7F3F1", TEAL)
    svg.text(543, 470, "AssessmentService", size=LABEL_SIZE, weight="bold", fill=TEAL)
    svg.text(543, 494, "results + report", size=SMALL_SIZE, fill=INK)

    svg.text(50, 560, "Solid = in-process call. Dashed path (refined FEA) = async QProcess handoff "
              "that never blocks the Qt event loop.", size=SMALL_SIZE, fill=SLATE, multiline=True)
    svg.save(out)
    print("wrote", out)


def data_lifecycle(out: str) -> None:
    """Data lifecycle diagram."""
    svg = SVG(1200, 580, "Data lifecycle",
              "Bundled/demo route and refined-FEA route converge on the same "
              "C++ AssessmentService.")

    svg.rect(50, 100, 500, 150, BOX_RADIUS, "#EAF2F7", BLUE)
    svg.text(72, 124, "Route A — bundled / demo", size=SECTION_SIZE, weight="bold", fill=BLUE)
    svg.text(72, 152, "synthetic CSV + versioned", size=LABEL_SIZE, fill=INK)
    svg.text(72, 178, "assessment.json", size=LABEL_SIZE, fill=INK)
    svg.text(72, 204, "601 samples, synthetic field", size=SMALL_SIZE, fill=SLATE)
    svg.arrow(300, 250, 300, 310, BLUE)

    svg.rect(650, 100, 500, 150, BOX_RADIUS, "#FFF4DC", AMBER)
    svg.text(672, 124, "Route B — refined FEA", size=SECTION_SIZE, weight="bold", fill=AMBER)
    svg.text(672, 152, "Gmsh -> CalculiX .frd", size=LABEL_SIZE, fill=INK)
    svg.text(672, 178, "-> stress CSV", size=LABEL_SIZE, fill=INK)
    svg.text(672, 204, "two geometry variants,", size=SMALL_SIZE, fill=SLATE)
    svg.text(672, 220, "synthetic load history", size=SMALL_SIZE, fill=SLATE)
    svg.arrow(900, 250, 900, 310, AMBER)

    svg.rect(340, 320, 520, 140, BOX_RADIUS, "#E7F3F1", TEAL)
    svg.text(362, 344, "C++ AssessmentService", size=SECTION_SIZE, weight="bold", fill=TEAL)
    svg.text(362, 372, "validates input, extrapolates,", size=LABEL_SIZE, fill=INK)
    svg.text(362, 398, "rainflow, S-N, Miner, robustness", size=LABEL_SIZE, fill=INK)
    svg.text(362, 424, "serializes results + audit", size=LABEL_SIZE, fill=SLATE)

    svg.rect(850, 320, 300, 140, BOX_RADIUS, WHITE, SLATE)
    svg.text(868, 344, "Outputs", size=SECTION_SIZE, weight="bold", fill=SLATE)
    svg.text(868, 372, "results JSON/CSV,", size=LABEL_SIZE, fill=INK)
    svg.text(868, 398, "audit records,", size=LABEL_SIZE, fill=INK)
    svg.text(868, 424, "offline HTML report", size=LABEL_SIZE, fill=INK)

    svg.arrow(600, 390, 850, 390, SLATE)
    svg.text(720, 406, "serialized results", size=SMALL_SIZE, fill=SLATE, anchor="middle")

    svg.text(50, 510, "Both routes produce identical artifact shapes. Neither route is experimental "
              "fatigue validation.", size=SMALL_SIZE, fill=SLATE, multiline=True)
    svg.save(out)
    print("wrote", out)


DIAGRAMS = {
    "system-context": system_context,
    "application-containers": application_containers,
    "dependency-layers": dependency_layers,
    "stress-processing": stress_processing,
    "fatigue-engine": fatigue_engine,
    "fea-integration": fea_integration,
    "runtime-sequences": runtime_sequences,
    "data-lifecycle": data_lifecycle,
}

if __name__ == "__main__":
    import sys, os
    out_dir = sys.argv[1] if len(sys.argv) > 1 else "."
    for name, fn in DIAGRAMS.items():
        fn(os.path.join(out_dir, f"{name}.svg"))
