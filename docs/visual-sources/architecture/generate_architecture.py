#!/usr/bin/env python3
"""HSA-UQ architecture diagram generator.

Produces clean, hand-layout C4-style architecture SVGs using a web-safe font
stack and measured text layout.  Documentation tooling only - not compiled into
the C++ application.

Design tokens (from docs/ui/DESIGN_TOKENS.md):
  ink       #111827 / #17212F  (primary text)
  slate     #5B6875            (secondary text / borders)
  blue      #245A7A            (primary / app nodes)
  teal      #0F766E            (domain nodes)
  amber     #9A6700            (external / hot-spot nodes)
  paper     #F5F7F9            (group background)
  grid      #D5DDE5            (grid / hairlines)

Font stack: "Segoe UI", "Noto Sans", "Arial", "sans-serif" (web-safe).
"""

from __future__ import annotations

import math
import xml.etree.ElementTree as ET
from xml.dom import minidom
from dataclasses import dataclass, field
from typing import List, Tuple

# ---------------------------------------------------------------------------
# Palette (design tokens)
# ---------------------------------------------------------------------------
INK = "#111827"
SLATE = "#5B6875"
BLUE = "#245A7A"
TEAL = "#0F766E"
AMBER = "#9A6700"
PAPER = "#F5F7F9"
GRID = "#D5DDE5"
WHITE = "#FFFFFF"
LINE_MUTED = "#C4D0DB"

FONT_STACK = "Segoe UI, Noto Sans, Arial, sans-serif"

# Node kind -> {edge, fill}
NODE_STYLES = {
    "app": {"edge": BLUE, "fill": "#EAF2F7", "text": BLUE},
    "domain": {"edge": TEAL, "fill": "#E7F3F1", "text": TEAL},
    "external": {"edge": AMBER, "fill": "#FFF4DC", "text": AMBER},
    "file": {"edge": SLATE, "fill": "#EEF1F4", "text": SLATE},
    "system": {"edge": INK, "fill": WHITE, "text": INK},
}


@dataclass
class Pt:
    x: float
    y: float


@dataclass
class Size:
    w: float
    h: float


def esc(s: str) -> str:
    return (s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;"))


def text_attrs(size: float, weight: str = "normal", fill: str = INK,
               anchor: str = "start") -> str:
    return (f"font-family='{FONT_STACK}' font-size=\"{size:.1f}\" "
            f'font-weight="{weight}" fill="{fill}" text-anchor="{anchor}"')


class SVG:
    """Minimal SVG builder with measured text boxes."""

    def __init__(self, width: float, height: float, title: str = "", desc: str = "",
                 background: str = "#FFFFFF"):
        self.w = width
        self.h = height
        self.parts: List[str] = []
        self.parts.append(
            f'<svg xmlns="http://www.w3.org/2000/svg" width="{width:.1f}" '
            f'height="{height:.1f}" viewBox="0 0 {width:.1f} {height:.1f}" '
            f'role="img" aria-labelledby="title desc">'
        )
        self.parts.append(f'<title id="title">{esc(title)}</title>')
        self.parts.append(f'<desc id="desc">{esc(desc)}</desc>')
        self.parts.append(
            '<defs><style>*{stroke-linejoin:round;stroke-linecap:round;}</style></defs>'
        )
        if background:
            # Full-page background so the diagram is readable on both light and
            # dark GitHub themes (text is near-black and would vanish on dark).
            self.parts.append(
                f'<rect x="0" y="0" width="{width:.1f}" height="{height:.1f}" '
                f'fill="{background}"/>'
            )

    def rect(self, x: float, y: float, w: float, h: float, rx: float,
             fill: str, stroke: str, sw: float = 1.4) -> None:
        self.parts.append(
            f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" '
            f'rx="{rx:.1f}" ry="{rx:.1f}" fill="{fill}" stroke="{stroke}" '
            f'stroke-width="{sw:.1f}"/>'
        )

    def text(self, x: float, y: float, s: str, size: float = 14.0,
             weight: str = "normal", fill: str = INK, anchor: str = "start",
             multiline: bool = False, line_height: float = 1.35) -> None:
        if multiline:
            lines = s.split("\n")
            for i, line in enumerate(lines):
                yy = y + i * size * line_height
                self.parts.append(
                    f'<text x="{x:.1f}" y="{yy:.1f}" {text_attrs(size, weight, fill, anchor)}>'
                    f'{esc(line)}</text>'
                )
        else:
            self.parts.append(
                f'<text x="{x:.1f}" y="{y:.1f}" {text_attrs(size, weight, fill, anchor)}>'
                f'{esc(s)}</text>'
            )

    def line(self, x1: float, y1: float, x2: float, y2: float,
             stroke: str = SLATE, sw: float = 1.4, dash: str = "") -> None:
        d = f' stroke-dasharray="{dash}"' if dash else ""
        self.parts.append(
            f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" '
            f'stroke="{stroke}" stroke-width="{sw:.1f}"{d}/>'
        )

    def arrow(self, x1: float, y1: float, x2: float, y2: float,
              stroke: str = SLATE, sw: float = 1.4, dash: str = "",
              head: bool = True) -> None:
        d = f' stroke-dasharray="{dash}"' if dash else ""
        self.parts.append(
            f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" '
            f'stroke="{stroke}" stroke-width="{sw:.1f}"{d}/>'
        )
        if head:
            # arrowhead at (x2,y2), pointing along the line direction
            dx = x2 - x1
            dy = y2 - y1
            length = math.hypot(dx, dy)
            if length > 0:
                ux, uy = dx / length, dy / length
                # perpendicular
                px, py = -uy, ux
                hw = 7.0  # head width
                hl = 9.0  # head length
                tip = (x2, y2)
                left = (x2 - ux * hl - px * hw, y2 - uy * hl - py * hw)
                right = (x2 - ux * hl + px * hw, y2 - uy * hl + py * hw)
                self.parts.append(
                    f'<polygon points="{tip[0]:.1f},{tip[1]:.1f} '
                    f'{left[0]:.1f},{left[1]:.1f} '
                    f'{right[0]:.1f},{right[1]:.1f}" fill="{stroke}"/>'
                )

    def pill(self, x: float, y: float, w: float, h: float,
             fill: str = WHITE, stroke: str = SLATE, sw: float = 1.0) -> None:
        self.parts.append(
            f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" '
            f'rx="{h/2:.1f}" ry="{h/2:.1f}" fill="{fill}" stroke="{stroke}" '
            f'stroke-width="{sw:.1f}"/>'
        )

    def save(self, path: str) -> None:
        xml = "".join(self.parts) + "</svg>"
        with open(path, "w", encoding="utf-8") as f:
            f.write(xml)


# ---------------------------------------------------------------------------
# Measured node sizing (approx. average char width for the font stack)
# ---------------------------------------------------------------------------
def char_width(size: float) -> float:
    # Approx 0.55 em for mixed case sans-serif
    return size * 0.55


def measure_lines(lines: List[str], size: float) -> Tuple[float, float]:
    w = max(char_width(size) * len(l) for l in lines) if lines else 0
    h = size * 1.35 * len(lines)
    return w, h


@dataclass
class Node:
    kind: str
    title: str
    body: List[str] = field(default_factory=list)
    pos: Pt = field(default_factory=lambda: Pt(0, 0))
    size: Size = field(default_factory=lambda: Size(0, 0))


def layout_node(node: Node, title_size: float = 17.0, body_size: float = 13.0,
                pad_x: float = 16.0, pad_y: float = 14.0,
                title_gap: float = 7.0) -> Size:
    """Compute node size from measured text; returns Size."""
    style = NODE_STYLES[node.kind]
    tw, th = measure_lines([node.title], title_size)
    bw, bh = measure_lines(node.body, body_size) if node.body else (0.0, 0.0)
    content_w = max(tw, bw)
    content_h = th + (title_gap + bh if node.body else 0.0)
    w = content_w + 2 * pad_x
    h = content_h + 2 * pad_y
    # Minimum node size
    w = max(w, 150.0)
    h = max(h, 70.0)
    node.size = Size(w, h)
    return node.size


def draw_node(svg: SVG, node: Node, title_size: float = 17.0,
              body_size: float = 13.0, pad_x: float = 16.0,
              pad_y: float = 14.0, title_gap: float = 7.0) -> None:
    style = NODE_STYLES[node.kind]
    w, h = node.size.w, node.size.h
    x, y = node.pos.x, node.pos.y
    rx = 8.0
    svg.rect(x, y, w, h, rx, style["fill"], style["edge"])
    # Title
    svg.text(x + pad_x, y + pad_y + title_size * 0.75, node.title,
             size=title_size, weight="bold", fill=style["text"])
    ty = y + pad_y + title_size * 1.35 + title_gap
    for line in node.body:
        svg.text(x + pad_x, ty + body_size * 0.75, line,
                 size=body_size, weight="normal", fill=INK)
        ty += body_size * 1.35


# ---------------------------------------------------------------------------
# Diagram builders
# ---------------------------------------------------------------------------

def system_context(out: str) -> None:
    """C4 system context: HSA-UQ plus people, external tools, data."""
    svg = SVG(1120, 640, "HSA-UQ system context",
              "C4 context view. Gmsh and CalculiX are external tools; HSA-UQ is "
              "the assessment boundary.")

    # System boundary box
    bx, by, bw, bh = 60, 90, 1000, 500
    svg.rect(bx, by, bw, bh, 10, WHITE, BLUE, sw=2.0)
    svg.text(bx + 20, by + 26, "HSA-UQ assessment boundary", size=20, weight="bold", fill=BLUE)
    svg.text(bx + 20, by + 52, "C++20 domain core + Qt desktop + CLI (one hsa_core library)",
             size=13, fill=SLATE)

    # Internal components
    comps = [
        ("hsa-uq-desktop", "Qt 6 GUI\nProjectModel, pages,\nmesh viewer, reports", "app", bx + 40, by + 90, 290, 170),
        ("hsa-uq-cli", "CLI11 commands\ninfo, validate, verify,\nrun, fea", "app", bx + 365, by + 90, 250, 170),
        ("hsa_core (library)", "Domain, application,\ninfrastructure, reporting.\nQt-independent.", "domain", bx + 40, by + 290, 575, 170),
    ]
    for title, body, kind, cx, cy, cw, ch in comps:
        node = Node(kind, title, body.split("\n"), Pt(cx, cy), Size(cw, ch))
        draw_node(svg, node)

    # External entities (outside boundary)
    ext = [
        ("Research engineer", "Chooses inputs,\nmethods, weld model.", "file", 60, 390),
        ("Gmsh", "External mesher\n(refined FEA path)", "external", 880, 150),
        ("CalculiX / ccx_i8", "External finite-element\nsolver", "external", 880, 270),
        ("Local files", "JSON config,\nstress CSV,\ndecks, outputs", "file", 880, 410),
        ("Assessment outputs", "Results JSON/CSV,\naudit records,\noffline HTML", "file", 880, 520),
    ]
    for title, body, kind, cx, cy in ext:
        node = Node(kind, title, body.split("\n"), Pt(cx, cy), Size(0, 0))
        layout_node(node, title_size=15, body_size=12, pad_x=14, pad_y=12)
        draw_node(svg, node, title_size=15, body_size=12, pad_x=14, pad_y=12)

    # Relationship arrows
    svg.arrow(210, 265, 210, 290, BLUE)          # desktop -> core top
    svg.arrow(440, 265, 440, 290, BLUE)          # cli -> core top
    svg.arrow(615, 375, 730, 375, AMBER)          # core -> Gmsh
    svg.arrow(615, 375, 730, 400, AMBER)          # core -> CalculiX (elbow-ish via two lines)
    svg.line(730, 400, 805, 400, AMBER)
    svg.arrow(805, 400, 845, 430, AMBER, head=True)
    svg.arrow(615, 375, 930, 460, SLATE, dash="4 3")  # core -> outputs (dashed data handoff)

    # labels
    svg.text(640, 362, "mesh / solve", size=11.5, fill=AMBER, anchor="middle")
    svg.text(780, 448, "fatigue CSV\n+ config", size=10.5, fill=SLATE, anchor="middle")

    svg.save(out)
    print("wrote", out)


def application_containers(out: str) -> None:
    """Container diagram: build targets and runtime processes."""
    svg = SVG(1120, 620, "Build targets and runtime processes",
              "Only the refined FEA path crosses into external Gmsh/CalculiX "
              "processes; the standard assessment stays in-process.")

    # Legend
    ly = 28
    svg.pill(60, ly, 130, 24, fill=WHITE, stroke=BLUE)
    svg.text(68, ly + 18, "Executable / process", size=12, weight="bold", fill=BLUE)
    svg.pill(220, ly, 150, 24, fill="#EAF2F7", stroke=TEAL)
    svg.text(228, ly + 18, "hsa_core library", size=12, weight="bold", fill=TEAL)
    svg.pill(405, ly, 170, 24, fill="#FFF4DC", stroke=AMBER)
    svg.text(413, ly + 18, "External process", size=12, weight="bold", fill=AMBER)
    svg.text(600, ly + 18, "solid = link / start   dashed = async QProcess handoff",
             size=11.5, fill=SLATE)

    # Desktop
    node = Node("app", "hsa-uq-desktop", ["Qt 6 Widgets GUI", "Standard assessments", "Refined FEA workflow", "src/gui"],
                Pt(60, 90), Size(300, 170))
    draw_node(svg, node)
    # CLI
    node = Node("app", "hsa-uq-cli", ["CLI11 entry point", "validate, verify, run, fea", "src/cli"],
                Pt(395, 90), Size(300, 170))
    draw_node(svg, node)
    # Core
    node = Node("domain", "hsa_core (static library)", ["Domain, application,", "infrastructure, reporting", "No Qt dependency", "src/domain, application,", "infrastructure, reporting"],
                Pt(730, 90), Size(330, 170))
    draw_node(svg, node)

    # Arrows
    svg.arrow(210, 260, 210, 290, BLUE)           # desktop -> core
    svg.arrow(545, 260, 730, 290, BLUE)           # cli -> core
    svg.text(435, 270, "links hsa_core", size=11, fill=SLATE, anchor="middle")

    # External QProcess (below)
    svg.rect(60, 360, 300, 120, 8, "#FFF4DC", AMBER, sw=1.6)
    svg.text(80, 380, "Python FEA workflow", size=14, weight="bold", fill=AMBER)
    svg.text(80, 402, "fea/pipeline.py +", size=12, fill=INK)
    svg.text(80, 422, "fea/connect_to_fatigue.py", size=12, fill=INK)
    svg.arrow(210, 480, 210, 520, AMBER)          # desktop -> python (QProcess)
    svg.text(210, 500, "QProcess, async", size=10.5, fill=AMBER, anchor="middle")

    svg.line(60, 500, 450, 500, AMBER)            # python -> cli
    svg.arrow(450, 500, 475, 510, AMBER)
    svg.text(255, 516, "runs CLI", size=10.5, fill=AMBER, anchor="middle")

    svg.save(out)
    print("wrote", out)


def dependency_layers(out: str) -> None:
    """Compile-time dependency layers inside hsa_core."""
    svg = SVG(1080, 620, "Compile-time dependency layers",
              "hsa_core is one Qt-independent static library linked by both "
              "applications.")

    layers = [
        ("Presentation", "hsa-uq-desktop + hsa-uq-cli", BLUE, "#EAF2F7", 60, 90, 480, 70),
        ("Application", "AssessmentService, repositories,\ndemo runner, orchestration", TEAL, "#E7F3F1", 60, 190, 480, 95),
        ("Domain", "Extrapolation, rainflow,\nS-N curves, thickness,\ndamage, robustness", TEAL, "#E7F3F1", 60, 315, 480, 120),
        ("Infrastructure", "JSON/CSV I/O, SHA-256,\naudit, serialization,\nFEA execution", SLATE, "#EEF1F4", 60, 465, 480, 110),
    ]
    for title, body, edge, fill, x, y, w, h in layers:
        svg.rect(x, y, w, h, 7, fill, edge)
        svg.text(x + 18, y + 26, title, size=16, weight="bold", fill=edge)
        ty = y + 52
        for line in body.split("\n"):
            svg.text(x + 18, ty + 13, line, size=12.5, fill=INK)
            ty += 17

    # Reporting (side)
    svg.rect(580, 190, 440, 120, 7, WHITE, BLUE)
    svg.text(598, 212, "Reporting", size=16, weight="bold", fill=BLUE)
    svg.text(598, 234, "Offline HTML report (Plotly.js\nvendored locally)", size=12.5, fill=INK)
    svg.text(598, 256, "src/reporting", size=12.5, fill=SLATE)

    # Arrows downward (dependencies)
    for y1, y2 in [(160, 190), (285, 315), (435, 465)]:
        svg.arrow(300, y1, 300, y2, SLATE)
    # reporting depends on infrastructure
    svg.arrow(800, 310, 800, 465, SLATE)

    svg.text(300, 168, "depends on", size=10.5, fill=SLATE, anchor="middle")
    svg.text(300, 303, "depends on", size=10.5, fill=SLATE, anchor="middle")
    svg.text(300, 453, "depends on", size=10.5, fill=SLATE, anchor="middle")
    svg.text(800, 320, "uses", size=10.5, fill=SLATE, anchor="middle")

    # Domain has no Qt note
    svg.text(60, 600, "Domain layer imports no Qt headers; GUI and CLI link the same hsa_core archive.",
             size=12, fill=SLATE, multiline=False)

    svg.save(out)
    print("wrote", out)


def stress_processing(out: str) -> None:
    """Stress-history processing pipeline (runPipeline)."""
    svg = SVG(1120, 560, "Stress-history processing pipeline",
              "Inside runPipeline(): sample reference positions -> weighted "
              "extrapolation -> thickness correction. Each stage returns Result<T, Error>.")

    stages = [
        ("1 · Sample", "Read configured reference\npositions (0.4t / 1.0t / …)", "domain", 60),
        ("2 · Extrapolate", "Apply exact IIW weights\n(linear 5/3, -2/3;\nquadratic 63/25, -56/25, 18/25)", "domain", 360),
        ("3 · Thickness", "Factor (tref/t)^nt\nwhen t > tref", "domain", 660),
        ("4 · Rainflow", "Count cycles; full = 1.0,\nresidual half = 0.5", "domain", 960),
    ]
    for title, body, kind, x in stages:
        node = Node(kind, title, body.split("\n"), Pt(x, 130), Size(0, 0))
        layout_node(node, title_size=16, body_size=12, pad_x=16, pad_y=14)
        draw_node(svg, node, title_size=16, body_size=12, pad_x=16, pad_y=14)

    # Arrows between stages
    nodes = stages
    for i in range(len(nodes) - 1):
        x1 = nodes[i][3] + 280  # right edge approx
        x2 = nodes[i + 1][3]
        svg.arrow(x1, 230, x2, 230, BLUE)
        svg.text((x1 + x2) / 2, 216, "Result<T, Error>", size=11, fill=SLATE, anchor="middle")

    svg.text(60, 470, "Stress is extrapolated at every time sample, then rainflow runs on the corrected "
              "history — not per reference point.", size=12.5, fill=INK, multiline=True)
    svg.save(out)
    print("wrote", out)


def fatigue_engine(out: str) -> None:
    """Fatigue chain from corrected history to Miner damage."""
    svg = SVG(1120, 560, "Fatigue engine",
              "Corrected hot-spot history -> cycle bins -> S-N lives -> "
              "Per-bin Miner damage -> total D. thesis_four_point convention.")

    stages = [
        ("Corrected history", "Thickness-corrected\nhot-spot stress (MPa)", "domain", 60),
        ("Rainflow counting", "thesis_four_point:\nfull = 1.0, half = 0.5", "domain", 320),
        ("S-N curve", "IIW FAT class:\nprimary + VA secondary\nknee + cut-off", "domain", 580),
        ("Miner damage", "D = Σ n_i / N_i\nper-bin contributions", "domain", 840),
    ]
    for title, body, kind, x in stages:
        node = Node(kind, title, body.split("\n"), Pt(x, 130), Size(0, 0))
        layout_node(node, title_size=16, body_size=12, pad_x=16, pad_y=14)
        draw_node(svg, node, title_size=16, body_size=12, pad_x=16, pad_y=14)

    for i in range(len(stages) - 1):
        x1 = stages[i][3] + 240
        x2 = stages[i + 1][3]
        svg.arrow(x1, 230, x2, 230, TEAL)
        svg.text((x1 + x2) / 2, 216, "CycleHistogram / SNLife", size=11, fill=SLATE, anchor="middle")

    svg.text(60, 470, "D >= 1 is a codified design criticality index, not a universal "
              "physical failure threshold.", size=12.5, fill=INK, multiline=True)
    svg.save(out)
    print("wrote", out)


def fea_integration(out: str) -> None:
    """Refined FEA-to-fatigue integration."""
    svg = SVG(1140, 600, "Refined FEA-to-fatigue integration",
              "FEAPage launches Python via QProcess; Python drives Gmsh/CalculiX, "
              "generates the fatigue CSV/config, then invokes the CLI.")

    boxes = [
        ("FEAPage (Qt GUI)", "Starts Python via\nQProcess (async)", "app", 60, 110, 260, 110),
        ("fea/pipeline.py", "Gmsh mesh -> C3D20R\nextrusion", "external", 360, 110, 260, 110),
        ("CalculiX ccx_i8", "Static solve, C3D20R\nelements", "external", 660, 110, 250, 110),
        ("Post-processing", "Stress recovery ->\n570-sample CSV", "external", 60, 270, 260, 110),
        ("hsa-uq-cli run", "AssessmentService\nevaluates fatigue CSV", "app", 360, 270, 280, 110),
        ("Results + report", "JSON, CSV, audit,\noffline HTML", "file", 680, 270, 250, 110),
    ]
    for title, body, kind, x, y, w, h in boxes:
        node = Node(kind, title, body.split("\n"), Pt(x, y), Size(w, h))
        draw_node(svg, node)

    svg.arrow(190, 220, 360, 220, AMBER)
    svg.text(275, 208, "QProcess", size=11, fill=AMBER, anchor="middle")
    svg.arrow(490, 220, 660, 220, AMBER)
    svg.text(575, 208, "solve", size=11, fill=AMBER, anchor="middle")
    svg.arrow(785, 220, 190, 270, AMBER)
    svg.line(785, 220, 785, 270, AMBER)
    svg.arrow(785, 270, 190, 270, AMBER)
    svg.text(500, 282, "CSV + config", size=10.5, fill=AMBER, anchor="middle")
    svg.arrow(490, 380, 490, 380, BLUE)  # placeholder no-op
    svg.arrow(490, 380, 640, 325, BLUE)
    svg.line(490, 380, 640, 380, BLUE)
    svg.arrow(640, 380, 640, 325, BLUE)
    svg.text(565, 394, "CLI run", size=10.5, fill=BLUE, anchor="middle")
    svg.arrow(930, 380, 930, 380, SLATE)
    svg.arrow(760, 380, 930, 380, SLATE)
    svg.text(845, 394, "report", size=10.5, fill=SLATE, anchor="middle")

    svg.text(60, 530, "The 570-sample histories are synthetic proportional scalings of one static "
              "FEA solution — not measured loading.", size=12, fill=SLATE, multiline=True)
    svg.save(out)
    print("wrote", out)


def runtime_sequences(out: str) -> None:
    """Observed runtime paths (CLI vs desktop vs refined FEA)."""
    svg = SVG(1140, 560, "Observed runtime paths",
              "CLI and desktop assessments share the C++ core in-process; only "
              "the refined FEA path is asynchronous and crosses process boundaries.")

    cols = [
        ("hsa-uq-cli", "CLI11 dispatch\nAssessmentService\nin-process", BLUE, 60),
        ("hsa-uq-desktop", "ProjectModel::run\nAssessmentService\nin-process, sync", BLUE, 390),
        ("Refined FEA", "QProcess -> Python\nGmsh -> CalculiX\n-> CLI", AMBER, 760),
    ]
    for title, body, color, x in cols:
        svg.rect(x, 90, 270, 260, 8, WHITE, color, sw=1.8)
        svg.text(x + 16, 114, title, size=16, weight="bold", fill=color)
        ty = 140
        for line in body.split("\n"):
            svg.text(x + 16, ty + 13, line, size=12.5, fill=INK)
            ty += 22

    # Converge to report
    svg.arrow(195, 350, 570, 410, BLUE)
    svg.arrow(525, 350, 570, 410, BLUE)
    svg.arrow(895, 350, 570, 410, AMBER)
    svg.rect(490, 420, 160, 70, 8, "#E7F3F1", TEAL)
    svg.text(508, 440, "AssessmentService", size=13, weight="bold", fill=TEAL)
    svg.text(508, 460, "results + report", size=11.5, fill=INK)

    svg.text(60, 510, "Solid = in-process call.  Dashed path (refined FEA) = async QProcess handoff "
              "that never blocks the Qt event loop.", size=12, fill=SLATE, multiline=True)
    svg.save(out)
    print("wrote", out)


def data_lifecycle(out: str) -> None:
    """Data lifecycle: bundled/demo and refined-FEA routes converge."""
    svg = SVG(1120, 540, "Data lifecycle",
              "Bundled/demo route and refined-FEA route converge on the same "
              "C++ AssessmentService. Arrows are data handoffs, not timing.")

    # Route A (top)
    svg.rect(60, 100, 470, 140, 8, "#EAF2F7", BLUE)
    svg.text(80, 122, "Route A — bundled / demo", size=15, weight="bold", fill=BLUE)
    svg.text(80, 146, "synthetic CSV + versioned\nassessment.json", size=12, fill=INK)
    svg.text(80, 170, "601 samples, synthetic field", size=12, fill=SLATE)
    svg.arrow(295, 240, 295, 290, BLUE)

    # Route B (bottom)
    svg.rect(590, 100, 470, 140, 8, "#FFF4DC", AMBER)
    svg.text(610, 122, "Route B — refined FEA", size=15, weight="bold", fill=AMBER)
    svg.text(610, 146, "Gmsh -> CalculiX .frd\n-> stress CSV", size=12, fill=INK)
    svg.text(610, 170, "two geometry variants,\nsynthetic load history", size=12, fill=SLATE)
    svg.arrow(825, 240, 825, 290, AMBER)

    # Converge
    svg.rect(330, 300, 460, 130, 8, "#E7F3F1", TEAL)
    svg.text(350, 322, "C++ AssessmentService", size=15, weight="bold", fill=TEAL)
    svg.text(350, 346, "validates input, extrapolates,\nrainflow, S-N, Miner, robustness", size=12, fill=INK)
    svg.text(350, 382, "serializes results + audit", size=12, fill=SLATE)

    # Outputs (right)
    svg.rect(830, 300, 230, 130, 8, WHITE, SLATE)
    svg.text(848, 322, "Outputs", size=15, weight="bold", fill=SLATE)
    svg.text(848, 346, "results JSON/CSV,\naudit records,\noffline HTML report", size=12, fill=INK)

    svg.arrow(560, 365, 830, 365, SLATE)
    svg.text(695, 379, "serialized results", size=10.5, fill=SLATE, anchor="middle")

    svg.text(60, 470, "Both routes produce identical artifact shapes. Neither route is experimental "
              "fatigue validation.", size=12, fill=SLATE, multiline=True)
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
