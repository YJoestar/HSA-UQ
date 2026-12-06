#!/usr/bin/env python3
"""HSA-UQ readable architecture SVG generator.

Generates clean, non-overlapping C4/runtime/pipeline architecture SVGs where
every connector attaches to exact node boundaries and every edge label sits
inside a crisp pill background.
"""

from __future__ import annotations

import argparse
from pathlib import Path
from typing import List, Tuple
from xml.sax.saxutils import escape

ROOT = Path(__file__).resolve().parents[3]
DEFAULT_OUT = ROOT / "docs" / "assets" / "architecture"

FONT = "Segoe UI, Roboto, Noto Sans, Arial, sans-serif"
MONO = "Consolas, Cascadia Code, Liberation Mono, monospace"

INK = "#0F172A"
SLATE = "#475569"
MUTED = "#64748B"
BLUE = "#1E567A"
BLUE_SOFT = "#EAF2F7"
TEAL = "#0F766E"
TEAL_SOFT = "#E6F4F1"
AMBER = "#9A6700"
AMBER_SOFT = "#FEF6E6"
FILE_BG = "#F1F5F9"
BORDER = "#CBD5E1"
PAPER = "#F8FAFC"
WHITE = "#FFFFFF"

STYLES = {
    "app": (BLUE, BLUE_SOFT),
    "domain": (TEAL, TEAL_SOFT),
    "external": (AMBER, AMBER_SOFT),
    "file": (SLATE, FILE_BG),
    "neutral": (SLATE, WHITE),
}


class Canvas:
    def __init__(self, w: int, h: int, title: str, desc: str) -> None:
        self.w = w
        self.h = h
        self.parts: List[str] = [
            f'<?xml version="1.0" encoding="utf-8"?>\n'
            f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" '
            f'viewBox="0 0 {w} {h}" role="img" aria-labelledby="title desc">\n'
            f'  <title id="title">{escape(title)}</title>\n'
            f'  <desc id="desc">{escape(desc)}</desc>\n'
            f'  <defs>\n'
            f'    <style>\n'
            f'      .sans {{ font-family: {FONT}; }}\n'
            f'      .mono {{ font-family: {MONO}; }}\n'
            f'    </style>\n'
        ]
        for name, col in [("blue", BLUE), ("teal", TEAL), ("amber", AMBER), ("slate", SLATE)]:
            self.parts.append(
                f'    <marker id="arr-{name}" markerWidth="9" markerHeight="9" refX="8" refY="4.5" orient="auto">\n'
                f'      <polygon points="0,1 8,4.5 0,8" fill="{col}"/>\n'
                f'    </marker>\n'
            )
        self.parts.append("  </defs>\n")
        self.parts.append(
            f'  <rect x="0" y="0" width="{w}" height="{h}" rx="16" fill="{WHITE}" stroke="{BORDER}" stroke-width="1.5"/>\n'
        )

    def header(self, title: str, subtitle: str) -> None:
        self.parts.append(f'  <text x="40" y="44" class="sans" font-size="24" font-weight="800" fill="{INK}">{escape(title)}</text>\n')
        self.parts.append(f'  <text x="40" y="70" class="sans" font-size="14" fill="{SLATE}">{escape(subtitle)}</text>\n')

    def footer(self, note: str) -> None:
        self.parts.append(f'  <text x="40" y="{self.h - 24}" class="sans" font-size="13" fill="{MUTED}">{escape(note)}</text>\n')

    def group(self, x: float, y: float, w: float, h: float, title: str, subtitle: str = "", color: str = BLUE) -> None:
        self.parts.append(
            f'  <rect x="{x}" y="{y}" width="{w}" height="{h}" rx="14" fill="{PAPER}" stroke="{color}" stroke-width="2" stroke-dasharray="6 4"/>\n'
        )
        self.parts.append(f'  <text x="{x + 20}" y="{y + 30}" class="sans" font-size="17" font-weight="800" fill="{color}">{escape(title)}</text>\n')
        if subtitle:
            self.parts.append(f'  <text x="{x + 20}" y="{y + 52}" class="sans" font-size="13" fill="{SLATE}">{escape(subtitle)}</text>\n')

    def box(self, x: float, y: float, w: float, h: float, title: str, lines: List[str], kind: str = "app") -> Tuple[float, float, float, float]:
        edge, fill = STYLES[kind]
        self.parts.append(f'  <rect x="{x}" y="{y}" width="{w}" height="{h}" rx="10" fill="{fill}" stroke="{edge}" stroke-width="1.8"/>\n')
        self.parts.append(f'  <text x="{x + 18}" y="{y + 30}" class="sans" font-size="16" font-weight="800" fill="{edge}">{escape(title)}</text>\n')
        for i, line in enumerate(lines):
            ly = y + 58 + i * 22
            self.parts.append(f'  <text x="{x + 18}" y="{ly}" class="sans" font-size="13.5" fill="{INK}">{escape(line)}</text>\n')
        return (x, y, w, h)

    def arrow(self, pts: List[Tuple[float, float]], color_name: str = "blue", dash: str = "", label: str = "", label_pos: Tuple[float, float] | None = None) -> None:
        col_map = {"blue": BLUE, "teal": TEAL, "amber": AMBER, "slate": SLATE}
        col = col_map[color_name]
        d = f' stroke-dasharray="{dash}"' if dash else ""
        path_d = "M " + " L ".join(f"{px},{py}" for px, py in pts)
        self.parts.append(
            f'  <path d="{path_d}" fill="none" stroke="{col}" stroke-width="2.2"{d} marker-end="url(#arr-{color_name})"/>\n'
        )
        if label:
            if label_pos is None:
                mx = sum(p[0] for p in pts) / len(pts)
                my = sum(p[1] for p in pts) / len(pts)
            else:
                mx, my = label_pos
            pw = max(72, len(label) * 7.6 + 22)
            self.parts.append(
                f'  <rect x="{mx - pw / 2:.1f}" y="{my - 13:.1f}" width="{pw:.1f}" height="24" rx="12" fill="{WHITE}" stroke="{col}" stroke-width="1.1"/>\n'
            )
            self.parts.append(
                f'  <text x="{mx:.1f}" y="{my + 3:.1f}" class="sans" font-size="12" font-weight="700" fill="{col}" text-anchor="middle">{escape(label)}</text>\n'
            )

    def save(self, path: Path) -> None:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text("".join(self.parts) + "</svg>\n", encoding="utf-8")
        print(f"wrote {path.relative_to(ROOT)}")


def build_01_system_context(out_dir: Path) -> None:
    c = Canvas(
        1240,
        660,
        "HSA-UQ system context",
        "C4 context diagram: Research engineer and local engineering files on the left, HSA-UQ assessment boundary in the center, and external Gmsh/CalculiX tools plus outputs on the right.",
    )
    c.header(
        "HSA-UQ system context",
        "C4 context view · Desktop & CLI share one Qt-independent hsa_core library; Gmsh & CalculiX are external",
    )

    # Left column: Actor + Inputs
    c.box(40, 128, 220, 134, "Research engineer", ["Selects datasets,", "IIW methods, S-N class,", "and sensitivity bounds"], "neutral")
    c.box(40, 344, 220, 150, "Local engineering files", ["JSON config (schema 1.0)", "Stress history CSV", "Gmsh / CalculiX decks", "(SHA-256 hashed)"], "file")

    # Center boundary: x=316 to x=910, y=104 to y=580
    c.group(316, 104, 596, 476, "HSA-UQ assessment boundary", "C++20 static core + Qt 6 GUI + CLI11 + Python FEA orchestrator", BLUE)
    c.box(344, 180, 250, 134, "hsa-uq-desktop", ["Qt 6 Widgets GUI", "ProjectModel, 3D wireframe,", "results & FEA monitor"], "app")
    c.box(634, 180, 250, 134, "hsa-uq-cli", ["CLI11 commands:", "info, validate, verify,", "run, fea"], "app")
    c.box(344, 392, 310, 152, "hsa_core (static library)", ["Domain, application,", "infrastructure, reporting", "Zero Qt dependency"], "domain")
    c.box(684, 392, 200, 152, "Python FEA glue", ["fea/pipeline.py", "postprocess.py", "connect_to_fatigue.py"], "external")

    # Right column: External FEA + Outputs
    c.box(970, 128, 230, 134, "Gmsh (external)", ["2D quad mesh &", "C3D20R extrusion", "(refined FEA path)"], "external")
    c.box(970, 290, 230, 134, "CalculiX / ccx_i8", ["External finite-element", "static stress solver", "(.inp → .frd)"], "external")
    c.box(970, 452, 230, 134, "Assessment outputs", ["Results JSON & CSV", "Deterministic audit", "Offline HTML report"], "file")

    # Clean non-overlapping arrows
    c.arrow([(260, 195), (344, 225)], "slate", label="uses", label_pos=(294, 192))
    c.arrow([(260, 418), (344, 448)], "slate", label="inputs", label_pos=(294, 412))
    c.arrow([(469, 314), (469, 392)], "blue", label="links", label_pos=(469, 353))
    c.arrow([(759, 314), (580, 392)], "blue", label="links", label_pos=(698, 354))
    c.arrow([(594, 275), (684, 392)], "amber", dash="6 4", label="QProcess", label_pos=(618, 306))
    c.arrow([(884, 420), (938, 420), (938, 195), (970, 195)], "amber", dash="6 4", label="mesh", label_pos=(938, 286))
    c.arrow([(884, 448), (970, 357)], "amber", dash="6 4", label="solve", label_pos=(938, 394))
    c.arrow([(654, 518), (970, 518)], "teal", label="writes reports", label_pos=(812, 518))

    c.footer("Evidence: CMakeLists.txt, src/gui/pages.cpp, src/cli/main.cpp, fea/pipeline.py. FEA tools are external dependencies.")
    c.save(out_dir / "01-system-context.svg")


def build_02_application_containers(out_dir: Path) -> None:
    c = Canvas(
        1240,
        620,
        "Applications and process boundaries",
        "Build targets and runtime process boundaries: desktop and CLI link hsa_core in-process, while the refined FEA path launches Python, Gmsh, CalculiX, and the CLI out-of-process.",
    )
    c.header(
        "Applications and process boundaries",
        "In-process C++ links (solid) versus out-of-process async execution (dashed)",
    )

    c.group(40, 108, 660, 440, "HSA-UQ C++ build targets", "In-process execution inside one native binary", BLUE)
    c.box(68, 180, 276, 144, "hsa-uq-desktop", ["Qt 6 Widgets GUI", "ProjectModel + FEAPage", "In-process assessment"], "app")
    c.box(68, 368, 276, 144, "hsa-uq-cli", ["CLI11 entry point", "info, validate, verify,", "run, fea subcommands"], "app")
    c.box(406, 260, 266, 168, "hsa_core (static library)", ["Domain math & pipeline", "Application services", "JSON/CSV/SHA-256 I/O", "Offline HTML reporting"], "domain")

    c.box(748, 140, 224, 150, "Python FEA process", ["fea/pipeline.py", "Orchestrates mesh/solve", "Generates 570-step CSV"], "external")
    c.box(1018, 120, 182, 114, "Gmsh", ["2D quad mesh &", "C3D20R extrusion"], "external")
    c.box(1018, 256, 182, 114, "CalculiX ccx_i8", ["Static FEA solve", "Produces .frd"], "external")
    c.box(748, 378, 452, 150, "Local filesystem & artifacts", ["Inputs: JSON config, stress CSV, .geo/.inp", "Outputs: results.json, cycle CSV, audit JSON,", "and offline HTML report"], "file")

    c.arrow([(344, 252), (406, 308)], "blue", label="links", label_pos=(376, 274))
    c.arrow([(344, 440), (406, 382)], "blue", label="links", label_pos=(376, 418))
    c.arrow([(344, 214), (748, 214)], "amber", dash="6 4", label="QProcess (async)", label_pos=(546, 214))
    c.arrow([(972, 180), (1018, 176)], "amber", dash="6 4")
    c.arrow([(972, 240), (1018, 308)], "amber", dash="6 4")
    c.arrow([(860, 290), (860, 378)], "slate", label="writes CSV", label_pos=(860, 334))
    c.arrow([(672, 404), (748, 434)], "teal", label="outputs", label_pos=(710, 414))

    c.footer("Solid arrows = compile-time link / in-process call. Dashed arrows = asynchronous QProcess or external subprocess boundary.")
    c.save(out_dir / "02-application-containers.svg")


def build_03_dependency_layers(out_dir: Path) -> None:
    c = Canvas(
        1180,
        620,
        "Compile-time dependency layers",
        "Static C++ organization inside hsa_core: Presentation depends on Application, Application depends on Domain and Infrastructure, Reporting depends on Domain and Infrastructure.",
    )
    c.header(
        "Compile-time dependency layers",
        "All core layers live inside the Qt-independent hsa_core static library",
    )

    c.box(44, 110, 520, 86, "Presentation (executables)", ["hsa-uq-desktop (Qt 6 Widgets)  +  hsa-uq-cli (CLI11)"], "app")
    c.group(44, 246, 1092, 326, "hsa_core (single static C++20 library)", "", TEAL)
    c.parts.append(f'  <text x="624" y="276" class="sans" font-size="13" fill="{SLATE}">Zero Qt headers · Shared by GUI, CLI &amp; unit tests</text>\n')

    c.box(74, 312, 460, 104, "Application (src/application/)", ["AssessmentService, DemoRunner, Repositories"], "app")
    c.box(74, 448, 460, 104, "Domain (src/domain/)", ["Extrapolation, Thickness, Rainflow, S-N, Miner, Robustness"], "domain")
    c.box(624, 312, 480, 104, "Reporting (src/reporting/)", ["Standalone offline HTML report (vendored Plotly.js)"], "app")
    c.box(624, 448, 480, 104, "Infrastructure (src/infrastructure/)", ["JSON config, CSV I/O, SHA-256, Audit, FEA execution"], "file")

    c.arrow([(304, 196), (304, 312)], "blue", label="depends on", label_pos=(304, 222))
    c.arrow([(304, 416), (304, 448)], "teal", label="uses", label_pos=(304, 432))
    c.arrow([(534, 364), (624, 364)], "slate", label="calls", label_pos=(579, 364))
    c.arrow([(534, 396), (624, 478)], "slate", label="I/O ports", label_pos=(579, 432))
    c.arrow([(864, 416), (864, 448)], "slate", label="audit/JSON", label_pos=(864, 432))

    c.footer("Arrow direction means 'depends on'. Layer boundaries are enforced via include/hsa/ headers and CMake target definitions.")
    c.save(out_dir / "03-dependency-layers.svg")


def build_05_stress_processing(out_dir: Path) -> None:
    c = Canvas(
        1240,
        520,
        "Stress-history processing pipeline",
        "Inside runPipeline(): validate CSV samples, extrapolate at every time step using exact IIW weights, apply thickness correction if t > t_ref, and feed the corrected history to rainflow counting.",
    )
    c.header(
        "Stress-history processing (src/domain/pipeline.cpp)",
        "Extrapolation and thickness scaling run on the full time history before rainflow cycle counting",
    )

    stages = [
        ("1 · Sample CSV", ["Load time_s & reference", "columns (0.4t, 0.9t,", "1.0t, 1.4t); verify finite", "and strictly monotonic"], "file"),
        ("2 · Extrapolate", ["Exact IIW type-a weights", "Linear: 5/3, −2/3", "Quad: 63/25, −56/25, 18/25", "Evaluated per sample"], "domain"),
        ("3 · Thickness", ["Factor = (t_ref / t)^n_t", "Applied only if t > t_ref", "Identity (1.0) otherwise", "Scales hot-spot series"], "domain"),
        ("4 · Rainflow input", ["Pass corrected history", "to RainflowCounter", "thesis_four_point", "(full 1.0, residual 0.5)"], "app"),
    ]
    bw, bh = 228, 210
    gap = 80
    x0 = 44
    y0 = 148
    for i, (title, lines, kind) in enumerate(stages):
        x = x0 + i * (bw + gap)
        c.box(x, y0, bw, bh, title, lines, kind)
        if i < len(stages) - 1:
            c.arrow([(x + bw, y0 + bh // 2), (x + bw + gap, y0 + bh // 2)], "blue", label="Result<T>", label_pos=(x + bw + gap / 2, y0 + bh // 2 - 24))

    c.footer("Every stage returns Result<T, Error> with explicit validation; rainflow never runs on unextrapolated reference points.")
    c.save(out_dir / "05-stress-processing.svg")


def build_06_fatigue_engine(out_dir: Path) -> None:
    c = Canvas(
        1240,
        520,
        "Fatigue engine pipeline",
        "Corrected hot-spot stress history enters RainflowCounter, produces a CycleHistogram, evaluates IIW FAT S-N lives with knee and cut-off, and accumulates Palmgren-Miner damage D.",
    )
    c.header(
        "Fatigue life & damage engine",
        "From thickness-corrected stress history to cycle histogram, S-N lives, and Palmgren–Miner sum",
    )

    stages = [
        ("1 · Corrected history", ["Thickness-scaled", "hot-spot stress σ_hs(t)", "(MPa at every time step)"], "domain"),
        ("2 · RainflowCounter", ["thesis_four_point", "Plateau compression,", "4-point pair removal,", "full = 1.0, half = 0.5"], "domain"),
        ("3 · SNCurve", ["IIW FAT class (MPa)", "Primary slope m1", "Secondary VA slope m2", "Knee Δσ_D & cut-off Δσ_L"], "app"),
        ("4 · MinerDamage", ["D = Σ (n_k / N_k)", "Ranges < Δσ_L add 0", "Per-bin breakdown +", "criticality flag (D ≥ 1)"], "external"),
    ]
    bw, bh = 228, 210
    gap = 80
    x0 = 44
    y0 = 148
    for i, (title, lines, kind) in enumerate(stages):
        x = x0 + i * (bw + gap)
        c.box(x, y0, bw, bh, title, lines, kind)
        if i < len(stages) - 1:
            lbl = ["σ_hs(t)", "Histogram", "N_k lives"][i]
            c.arrow([(x + bw, y0 + bh // 2), (x + bw + gap, y0 + bh // 2)], "teal", label=lbl, label_pos=(x + bw + gap / 2, y0 + bh // 2 - 24))

    c.footer("D ≥ 1 is reported as a codified design criticality index, not a universal physical failure threshold.")
    c.save(out_dir / "06-fatigue-engine.svg")


def build_12_fea_integration(out_dir: Path) -> None:
    c = Canvas(
        1240,
        580,
        "Refined FEA-to-fatigue integration",
        "Qt FEAPage launches Python via QProcess, Python drives Gmsh and CalculiX ccx_i8, post-processes stress recovery into a 570-sample synthetic CSV, and invokes hsa-uq-cli run.",
    )
    c.header(
        "Refined FEA-to-fatigue integration",
        "Asynchronous QProcess orchestration of Gmsh, CalculiX ccx_i8, and hsa-uq-cli",
    )

    # Top row (left to right)
    c.box(44, 128, 320, 146, "1 · FEAPage (Qt 6 GUI)", ["Streams stdout/stderr", "via async QProcess", "(never blocks UI loop)"], "app")
    c.box(460, 128, 320, 146, "2 · fea/pipeline.py", ["Generates Gmsh .msh", "Extrudes C3D20R mesh", "Builds CalculiX .inp"], "external")
    c.box(876, 128, 320, 146, "3 · CalculiX ccx_i8", ["External static solve", "Outputs nodal/element", "stresses in .frd"], "external")

    # Bottom row (right to left flow or left to right aligned cleanly!)
    # Let's go right-to-left or straight down from CalculiX -> Postprocess -> CLI -> Report, or cleaner:
    # Bottom row left-to-right: 4 Postprocess (left), 5 CLI (center), 6 Report (right), with clean elbow from box 3 to box 4!
    c.box(44, 356, 320, 146, "4 · Post-process & scale", ["Recovers stresses at x/t", "Applies 570-sample", "proportional load scaling"], "external")
    c.box(460, 356, 320, 146, "5 · hsa-uq-cli run", ["Runs AssessmentService", "Extrapolate → Thickness →", "Rainflow → Miner damage"], "app")
    c.box(876, 356, 320, 146, "6 · Results & report", ["results.json, cycle CSV,", "SHA-256 audit records,", "offline report.html"], "file")

    c.arrow([(364, 201), (460, 201)], "amber", dash="6 4", label="QProcess", label_pos=(412, 178))
    c.arrow([(780, 201), (876, 201)], "amber", label="ccx_i8", label_pos=(828, 178))
    c.arrow([(1036, 274), (1036, 314), (204, 314), (204, 356)], "amber", label=".frd stress recovery", label_pos=(620, 314))
    c.arrow([(364, 429), (460, 429)], "blue", label="CSV + JSON", label_pos=(412, 406))
    c.arrow([(780, 429), (876, 429)], "teal", label="artifacts", label_pos=(828, 406))

    c.footer("Note: Generated 570-sample histories are synthetic proportional scalings of one static FEA solution, not measured loading.")
    c.save(out_dir / "12-fea-integration-architecture.svg")


def build_17_runtime_sequences(out_dir: Path) -> None:
    c = Canvas(
        1240,
        650,
        "Observed runtime execution paths",
        "Three runtime paths: CLI and Desktop standard assessments execute AssessmentService synchronously in-process; the Refined FEA path runs asynchronously via QProcess and external tools before invoking the CLI.",
    )
    c.header(
        "Observed runtime execution paths",
        "CLI and Desktop run AssessmentService in-process (solid); Refined FEA crosses process boundaries via QProcess (dashed)",
    )

    # Three crisp horizontal swimlanes
    lanes = [
        (110, "Lane 1 · CLI Assessment (in-process)", BLUE, BLUE_SOFT, [
            ("hsa-uq-cli", ["CLI11 parses run", "<config.json>"], "app", 70),
            ("AssessmentService", ["Validates JSON/CSV", "Computes SHA-256"], "domain", 350),
            ("hsa_core::runPipeline", ["Extrapolate → Thickness", "→ Rainflow → Miner"], "domain", 640),
            ("Audit & HTML Report", ["Writes results.json,", "audit & report.html"], "file", 930),
        ], False),
        (280, "Lane 2 · Desktop Assessment (in-process, sync)", TEAL, TEAL_SOFT, [
            ("hsa-uq-desktop", ["Qt 6 UI triggers", "ProjectModel::run()"], "app", 70),
            ("AssessmentService", ["Shared C++ core", "(zero Qt dependency)"], "domain", 350),
            ("hsa_core::runPipeline", ["Extrapolate → Thickness", "→ Rainflow → Miner"], "domain", 640),
            ("UI Charts & HTML", ["Updates Qt plots &", "exports offline report"], "file", 930),
        ], False),
        (450, "Lane 3 · Refined FEA Workflow (async QProcess)", AMBER, AMBER_SOFT, [
            ("FEAPage (Qt 6 UI)", ["Starts async QProcess", "(UI stays responsive)"], "app", 70),
            ("fea/pipeline.py", ["Drives Gmsh (.msh) &", "CalculiX ccx_i8 (.frd)"], "external", 350),
            ("Stress Recovery", ["Extracts x/t series &", "570-sample CSV"], "external", 640),
            ("hsa-uq-cli run", ["Subprocess runs", "AssessmentService"], "domain", 930),
        ], True),
    ]

    for ly, ltitle, lcol, lbg, boxes, is_async in lanes:
        c.parts.append(f'  <rect x="40" y="{ly}" width="1160" height="150" rx="12" fill="{PAPER}" stroke="{BORDER}" stroke-width="1.4"/>\n')
        c.parts.append(f'  <text x="64" y="{ly + 26}" class="sans" font-size="14" font-weight="800" fill="{lcol}">{escape(ltitle)}</text>\n')
        bw, bh = 224, 96
        by = ly + 38
        for i, (btitle, blines, bkind, bx) in enumerate(boxes):
            c.box(bx, by, bw, bh, btitle, blines, bkind)
            if i < len(boxes) - 1:
                nx = boxes[i + 1][3]
                dash = "6 4" if is_async else ""
                cname = "amber" if is_async else ("teal" if lcol == TEAL else "blue")
                c.arrow([(bx + bw, by + bh // 2), (nx, by + bh // 2)], cname, dash=dash)

    c.footer("Solid connectors = synchronous in-process C++ calls. Dashed connectors = asynchronous QProcess / external subprocess boundaries.")
    c.save(out_dir / "17-runtime-sequences.svg")


def build_20_data_lifecycle(out_dir: Path) -> None:
    c = Canvas(
        1240,
        560,
        "HSA-UQ data lifecycle",
        "Route A (bundled synthetic or user CSV + JSON) and Route B (Gmsh + CalculiX refined FEA) converge on the same C++ AssessmentService to emit identical auditable outputs.",
    )
    c.header(
        "Data lifecycle & artifact convergence",
        "Both file-based inputs and refined FEA outputs pass through the same C++ AssessmentService",
    )

    c.box(44, 120, 440, 140, "Route A · Direct CSV & JSON", ["User or bundled synthetic CSV", "Versioned assessment.json (schema 1.0)", "SHA-256 recorded at load"], "app")
    c.box(44, 320, 440, 140, "Route B · Refined FEA workflow", ["Gmsh mesh → CalculiX ccx_i8 .frd", "Stress recovery → 570-sample CSV", "Two geometry variants (not measured load)"], "external")

    c.box(556, 210, 316, 160, "C++ AssessmentService", ["Validates inputs & schema", "Extrapolate → Thickness → Rainflow", "Evaluates S-N, Miner & robustness", "Records deterministic + volatile audit"], "domain")
    c.box(944, 210, 252, 160, "Auditable outputs", ["results.json & cycle CSV", "audit_deterministic.json", "audit_volatile.json", "Offline HTML (Plotly.js)"], "file")

    c.arrow([(484, 190), (556, 260)], "blue", label="inputs", label_pos=(520, 212))
    c.arrow([(484, 390), (556, 320)], "amber", dash="6 4", label="CSV", label_pos=(520, 368))
    c.arrow([(872, 290), (944, 290)], "teal", label="writes", label_pos=(908, 268))

    c.footer("Both routes produce identical output schemas and SHA-256 provenance metadata. Synthetic data is never presented as experimental validation.")
    c.save(out_dir / "20-data-lifecycle.svg")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out-dir", type=Path, default=DEFAULT_OUT)
    args = parser.parse_args()
    out_dir: Path = args.out_dir

    build_01_system_context(out_dir)
    build_02_application_containers(out_dir)
    build_03_dependency_layers(out_dir)
    build_05_stress_processing(out_dir)
    build_06_fatigue_engine(out_dir)
    build_12_fea_integration(out_dir)
    build_17_runtime_sequences(out_dir)
    build_20_data_lifecycle(out_dir)


if __name__ == "__main__":
    main()
