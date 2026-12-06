#!/usr/bin/env python3
"""Generate crisp, accessible SVG illustrations for HSA-UQ README & docs.

Generates:
  - docs/assets/illustrations/project-hero.svg
  - docs/assets/illustrations/welded-joint-concept.svg
  - docs/assets/illustrations/hotspot-extrapolation-concept.svg
  - docs/assets/readme/assessment-pipeline.svg
  - docs/assets/readme/desktop-preview.svg
"""

from __future__ import annotations

from pathlib import Path
from xml.sax.saxutils import escape

ROOT = Path(__file__).resolve().parents[3]

FONT = "Segoe UI, Roboto, Noto Sans, Arial, sans-serif"
MONO = "Consolas, Cascadia Code, Liberation Mono, monospace"

INK = "#0F172A"
SLATE = "#475569"
MUTED = "#64748B"
BLUE = "#1E567A"
BLUE_SOFT = "#EAF2F7"
BLUE_MID = "#3B82A6"
TEAL = "#0F766E"
TEAL_SOFT = "#E6F4F1"
AMBER = "#9A6700"
AMBER_SOFT = "#FEF6E6"
RED = "#B91C1C"
RED_SOFT = "#FEE2E2"
BORDER = "#CBD5E1"
PAPER = "#F8FAFC"
WHITE = "#FFFFFF"


def svg_header(w: int, h: int, title: str, desc: str) -> str:
    return (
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
    )


def write_svg(rel_path: str, content: str) -> None:
    target = ROOT / rel_path
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text(content, encoding="utf-8")
    print(f"wrote {rel_path}")


def build_project_hero() -> None:
    w, h = 1200, 360
    parts = [
        svg_header(
            w,
            h,
            "HSA-UQ — Hot-Spot Analysis with Uncertainty Quantification",
            "Hero banner showing the HSA-UQ title, technical scope badges, and a welded joint schematic with hot-spot stress flow converging at the weld toe.",
        ),
        '    <linearGradient id="heroBg" x1="0%" y1="0%" x2="100%" y2="100%">\n'
        '      <stop offset="0%" stop-color="#FFFFFF"/>\n'
        '      <stop offset="100%" stop-color="#F1F5F9"/>\n'
        '    </linearGradient>\n'
        '    <linearGradient id="weldGrad" x1="0%" y1="0%" x2="100%" y2="100%">\n'
        '      <stop offset="0%" stop-color="#FDE68A"/>\n'
        '      <stop offset="100%" stop-color="#F59E0B" stop-opacity="0.35"/>\n'
        '    </linearGradient>\n'
        '    <radialGradient id="hotspotGlow" cx="50%" cy="50%" r="50%">\n'
        '      <stop offset="0%" stop-color="#DC2626" stop-opacity="0.35"/>\n'
        '      <stop offset="100%" stop-color="#DC2626" stop-opacity="0"/>\n'
        '    </radialGradient>\n'
        '    <marker id="flowArr" markerWidth="8" markerHeight="8" refX="7" refY="4" orient="auto">\n'
        '      <polygon points="0,1 8,4 0,7" fill="#1E567A"/>\n'
        '    </marker>\n'
        '  </defs>\n',
        f'  <rect x="0" y="0" width="{w}" height="{h}" rx="18" fill="url(#heroBg)" stroke="{BORDER}" stroke-width="1.5"/>\n',
        # Left column: Logo mark + Title + Subtitle + Badges
        '  <g transform="translate(44, 42)">\n',
        # Mini brand icon
        f'    <rect x="0" y="0" width="52" height="52" rx="12" fill="{BLUE}"/>\n',
        '    <path d="M8 34h10l6-16 8 22 6-15h6" fill="none" stroke="#7DD3FC" stroke-width="3.2" stroke-linecap="round" stroke-linejoin="round"/>\n',
        '    <circle cx="24" cy="18" r="4" fill="#FBBF24"/>\n',
        f'    <text x="68" y="24" class="sans" font-size="13" font-weight="700" fill="{TEAL}" letter-spacing="1.4">STRUCTURAL FATIGUE FRAMEWORK</text>\n',
        f'    <text x="68" y="54" class="sans" font-size="36" font-weight="800" fill="{INK}">HSA-UQ</text>\n',
        '  </g>\n',
        f'  <text x="44" y="138" class="sans" font-size="19" font-weight="600" fill="{BLUE}">Hot-Spot Analysis &amp; Deterministic Sensitivity Quantification</text>\n',
        f'  <text x="44" y="170" class="sans" font-size="14.5" fill="{SLATE}">Traceable C++20 post-processing for welded structures: IIW linear &amp; quadratic</text>\n',
        f'  <text x="44" y="192" class="sans" font-size="14.5" fill="{SLATE}">extrapolation, four-point rainflow counting, FAT S-N curves, thickness correction,</text>\n',
        f'  <text x="44" y="214" class="sans" font-size="14.5" fill="{SLATE}">Palmgren–Miner accumulation, and offline HTML audit reports.</text>\n',
        # Feature pills
        f'  <rect x="44" y="248" width="150" height="34" rx="17" fill="{BLUE_SOFT}" stroke="{BLUE_MID}" stroke-width="1.2"/>\n',
        f'  <text x="119" y="270" class="sans" font-size="13" font-weight="700" fill="{BLUE}" text-anchor="middle">C++20 · hsa_core</text>\n',
        f'  <rect x="206" y="248" width="150" height="34" rx="17" fill="{TEAL_SOFT}" stroke="{TEAL}" stroke-width="1.2"/>\n',
        f'  <text x="281" y="270" class="sans" font-size="13" font-weight="700" fill="{TEAL}" text-anchor="middle">Qt 6 + CLI11</text>\n',
        f'  <rect x="368" y="248" width="166" height="34" rx="17" fill="{AMBER_SOFT}" stroke="{AMBER}" stroke-width="1.2"/>\n',
        f'  <text x="451" y="270" class="sans" font-size="13" font-weight="700" fill="{AMBER}" text-anchor="middle">AV1–AV10 Verified</text>\n',
        f'  <text x="44" y="320" class="sans" font-size="12.5" fill="{MUTED}">Conceptual schematic · Synthetic demos &amp; external Gmsh/CalculiX FEA orchestration</text>\n',
        # Right visual card: Welded T-joint & stress convergence
        f'  <rect x="640" y="28" width="524" height="304" rx="14" fill="{WHITE}" stroke="{BORDER}" stroke-width="1.4"/>\n',
        f'  <text x="664" y="56" class="sans" font-size="12" font-weight="700" fill="{MUTED}" letter-spacing="1.0">IIW TYPE-A WELD TOE EXTRAPOLATION</text>\n',
        # Main base plate (horizontal)
        f'  <rect x="676" y="210" width="452" height="68" fill="#F1F5F9" stroke="{INK}" stroke-width="1.8"/>\n',
        # Vertical attachment plate (T-joint)
        f'  <rect x="740" y="96" width="52" height="114" fill="#E2E8F0" stroke="{INK}" stroke-width="1.8"/>\n',
        # Weld fillet (right toe at x=840, y=210)
        f'  <path d="M 792 152 Q 804 196 840 210 L 792 210 Z" fill="url(#weldGrad)" stroke="{AMBER}" stroke-width="1.8"/>\n',
        f'  <path d="M 740 152 Q 728 196 696 210 L 740 210 Z" fill="url(#weldGrad)" stroke="{AMBER}" stroke-width="1.8"/>\n',
        # Stress flow streamlines curving from vertical attachment + plate into weld toe (840, 210)
        f'  <path d="M 776 112 C 776 174 804 202 834 210" fill="none" stroke="{BLUE_MID}" stroke-width="2.0" stroke-dasharray="5 4" marker-end="url(#flowArr)"/>\n',
        f'  <path d="M 1098 232 C 990 232 900 226 848 214" fill="none" stroke="{BLUE}" stroke-width="2.2" marker-end="url(#flowArr)"/>\n',
        f'  <path d="M 1098 256 C 980 256 890 250 812 246" fill="none" stroke="{BLUE_MID}" stroke-width="1.8"/>\n',
        # Hot-spot glow & marker at weld toe (840, 210)
        '  <circle cx="840" cy="210" r="24" fill="url(#hotspotGlow)"/>\n',
        f'  <circle cx="840" cy="210" r="5.5" fill="{RED}" stroke="{WHITE}" stroke-width="1.5"/>\n',
        # Leader line to hot-spot label (above plate, clear of everything)
        f'  <line x1="840" y1="204" x2="840" y2="112" stroke="{RED}" stroke-width="1.5" stroke-dasharray="3 3"/>\n',
        f'  <rect x="810" y="84" width="114" height="28" rx="6" fill="{RED_SOFT}" stroke="{RED}" stroke-width="1.2"/>\n',
        f'  <text x="867" y="103" class="sans" font-size="12.5" font-weight="700" fill="{RED}" text-anchor="middle">Weld toe (x = 0)</text>\n',
        # Extrapolation curve above surface connecting 1.4t -> 1.0t -> 0.9t -> 0.4t -> 0
        f'  <path d="M 1092 172 Q 975 154 840 132" fill="none" stroke="{TEAL}" stroke-width="2.6"/>\n',
        f'  <circle cx="840" cy="132" r="4.5" fill="{RED}"/>\n',
        f'  <text x="952" y="124" class="sans" font-size="12.5" font-weight="700" fill="{TEAL}">σ_hs extrapolated</text>\n',
        # Reference point vertical ticks & dots on top plate surface y=210
        # x=840 (0), x=912 (0.4t), x=1002 (0.9t), x=1020 (1.0t), x=1092 (1.4t)
        f'  <line x1="912" y1="143" x2="912" y2="210" stroke="{MUTED}" stroke-width="1" stroke-dasharray="3 3"/>\n',
        f'  <circle cx="912" cy="210" r="4" fill="{BLUE}"/>\n',
        f'  <line x1="1002" y1="158" x2="1002" y2="210" stroke="{MUTED}" stroke-width="1" stroke-dasharray="3 3"/>\n',
        f'  <circle cx="1002" cy="210" r="4" fill="{TEAL}"/>\n',
        f'  <line x1="1020" y1="160" x2="1020" y2="210" stroke="{MUTED}" stroke-width="1" stroke-dasharray="3 3"/>\n',
        f'  <circle cx="1020" cy="210" r="4" fill="{BLUE}"/>\n',
        f'  <line x1="1092" y1="172" x2="1092" y2="210" stroke="{MUTED}" stroke-width="1" stroke-dasharray="3 3"/>\n',
        f'  <circle cx="1092" cy="210" r="4" fill="{TEAL}"/>\n',
        # Reference labels cleanly placed below plate (y=302)
        f'  <line x1="840" y1="278" x2="840" y2="290" stroke="{SLATE}" stroke-width="1.2"/>\n',
        f'  <text x="840" y="306" class="mono" font-size="12" font-weight="700" fill="{RED}" text-anchor="middle">0</text>\n',
        f'  <line x1="912" y1="278" x2="912" y2="290" stroke="{SLATE}" stroke-width="1.2"/>\n',
        f'  <text x="912" y="306" class="mono" font-size="12" font-weight="700" fill="{BLUE}" text-anchor="middle">0.4t</text>\n',
        f'  <line x1="1002" y1="278" x2="1002" y2="290" stroke="{SLATE}" stroke-width="1.2"/>\n',
        f'  <text x="990" y="306" class="mono" font-size="12" font-weight="700" fill="{TEAL}" text-anchor="middle">0.9t</text>\n',
        f'  <line x1="1020" y1="278" x2="1020" y2="290" stroke="{SLATE}" stroke-width="1.2"/>\n',
        f'  <text x="1032" y="306" class="mono" font-size="12" font-weight="700" fill="{BLUE}" text-anchor="middle">1.0t</text>\n',
        f'  <line x1="1092" y1="278" x2="1092" y2="290" stroke="{SLATE}" stroke-width="1.2"/>\n',
        f'  <text x="1092" y="306" class="mono" font-size="12" font-weight="700" fill="{TEAL}" text-anchor="middle">1.4t</text>\n',
        '</svg>\n',
    ]
    write_svg("docs/assets/illustrations/project-hero.svg", "".join(parts))


def build_assessment_pipeline() -> None:
    w, h = 1320, 380
    stages = [
        ("1", "Validate", ["JSON schema & CSV", "Monotonic time", "SHA-256 checksums"], BLUE, BLUE_SOFT, "#FFFFFF"),
        ("2", "Extrapolate", ["IIW linear (5/3, −2/3)", "Quadratic (63/25, …)", "Exact weights"], BLUE, BLUE_SOFT, "#FFFFFF"),
        ("3", "Thickness", ["(t_ref / t)^n_t", "Applied if t > t_ref", "Identity at t = t_ref"], BLUE, BLUE_SOFT, "#FFFFFF"),
        ("4", "Rainflow", ["thesis_four_point", "Full cycle = 1.0", "Residual half = 0.5"], TEAL, TEAL_SOFT, "#FFFFFF"),
        ("5", "Evaluate S-N", ["IIW FAT class", "m1 / m2 branches", "Knee Δσ_D & cut-off"], TEAL, TEAL_SOFT, "#FFFFFF"),
        ("6", "Accumulate", ["Palmgren–Miner D", "Per-bin n_k / N_k", "Sensitivity sweeps"], AMBER, AMBER_SOFT, "#FFFFFF"),
        ("7", "Report", ["JSON & CSV exports", "Audit provenance", "Offline HTML report"], TEAL, TEAL_SOFT, TEAL_SOFT),
    ]
    parts = [
        svg_header(
            w,
            h,
            "HSA-UQ seven-stage assessment pipeline",
            "Seven documented stages in C++ runPipeline and AssessmentService: Validate, Extrapolate, Thickness, Rainflow, Evaluate S-N, Accumulate, and Report.",
        ),
        '    <marker id="pipeArr" markerWidth="9" markerHeight="9" refX="7" refY="4.5" orient="auto">\n'
        f'      <polygon points="0,1 8,4.5 0,8" fill="{BLUE}"/>\n'
        '    </marker>\n'
        '  </defs>\n',
        f'  <rect x="0" y="0" width="{w}" height="{h}" rx="16" fill="{PAPER}" stroke="{BORDER}" stroke-width="1.5"/>\n',
        f'  <text x="36" y="42" class="sans" font-size="12" font-weight="700" fill="{SLATE}" letter-spacing="1.4">DOCUMENTED NUMERICAL PIPELINE (src/domain/pipeline.cpp)</text>\n',
        f'  <text x="36" y="74" class="sans" font-size="24" font-weight="800" fill="{INK}">Seven traceable stages from stress history to auditable fatigue report</text>\n',
    ]

    card_w = 156
    gap = 24
    start_x = 36
    card_y = 104
    card_h = 204
    for i, (num, title, lines, accent, badge_bg, card_bg) in enumerate(stages):
        x = start_x + i * (card_w + gap)
        stroke = accent if i == len(stages) - 1 else BORDER
        parts.append(
            f'  <rect x="{x}" y="{card_y}" width="{card_w}" height="{card_h}" rx="12" '
            f'fill="{card_bg}" stroke="{stroke}" stroke-width="1.8"/>\n'
        )
        parts.append(
            f'  <rect x="{x + 14}" y="{card_y + 14}" width="28" height="28" rx="14" fill="{accent}"/>\n'
        )
        parts.append(
            f'  <text x="{x + 28}" y="{card_y + 33}" class="sans" font-size="14" font-weight="700" '
            f'fill="{WHITE}" text-anchor="middle">{num}</text>\n'
        )
        parts.append(
            f'  <text x="{x + 14}" y="{card_y + 68}" class="sans" font-size="17" font-weight="700" fill="{INK}">{escape(title)}</text>\n'
        )
        for j, line in enumerate(lines):
            ly = card_y + 98 + j * 25
            parts.append(
                f'  <text x="{x + 14}" y="{ly}" class="sans" font-size="13" fill="{SLATE}">{escape(line)}</text>\n'
            )
        if i < len(stages) - 1:
            ax1 = x + card_w + 3
            ax2 = x + card_w + gap - 3
            ay = card_y + card_h // 2
            parts.append(
                f'  <line x1="{ax1}" y1="{ay}" x2="{ax2}" y2="{ay}" stroke="{BLUE}" stroke-width="2.4" marker-end="url(#pipeArr)"/>\n'
            )

    parts.append(
        f'  <text x="36" y="348" class="sans" font-size="13" fill="{MUTED}">Thickness correction scales the extrapolated hot-spot history before thesis_four_point rainflow counting and S-N damage evaluation.</text>\n'
    )
    parts.append("</svg>\n")
    write_svg("docs/assets/readme/assessment-pipeline.svg", "".join(parts))


def build_desktop_preview() -> None:
    w, h = 1200, 680
    parts = [
        svg_header(
            w,
            h,
            "HSA-UQ desktop interface preview",
            "Illustrative SVG preview of the Qt 6 desktop application showing sidebar navigation, verified synthetic demo KPI cards, and extrapolated stress histories.",
        ),
        '  </defs>\n',
        f'  <rect x="0" y="0" width="{w}" height="{h}" rx="18" fill="#E2E8F0"/>\n',
        f'  <rect x="18" y="18" width="{w - 36}" height="{h - 36}" rx="14" fill="{WHITE}" stroke="{BORDER}" stroke-width="1.8"/>\n',
        # Top window bar
        f'  <rect x="18" y="18" width="{w - 36}" height="50" rx="14" fill="{PAPER}"/>\n',
        f'  <rect x="18" y="54" width="{w - 36}" height="14" fill="{PAPER}"/>\n',
        f'  <line x1="18" y1="68" x2="{w - 18}" y2="68" stroke="{BORDER}" stroke-width="1.5"/>\n',
        f'  <circle cx="46" cy="43" r="7" fill="{BLUE}"/>\n',
        f'  <text x="64" y="49" class="sans" font-size="16" font-weight="800" fill="{INK}">HSA-UQ Desktop</text>\n',
        f'  <text x="196" y="48" class="sans" font-size="12.5" fill="{MUTED}">Qt 6 Widgets · hsa_core v1.0.0</text>\n',
        f'  <rect x="1032" y="30" width="128" height="26" rx="13" fill="{TEAL_SOFT}" stroke="{TEAL}" stroke-width="1"/>\n',
        f'  <text x="1096" y="48" class="sans" font-size="11.5" font-weight="700" fill="{TEAL}" text-anchor="middle">AV1–AV10 PASS</text>\n',
        # Sidebar
        f'  <rect x="18" y="68" width="236" height="{h - 86}" fill="{PAPER}"/>\n',
        f'  <line x1="254" y1="68" x2="254" y2="{h - 18}" stroke="{BORDER}" stroke-width="1.5"/>\n',
        f'  <text x="44" y="106" class="sans" font-size="11.5" font-weight="700" fill="{MUTED}" letter-spacing="1.0">ASSESSMENT</text>\n',
        f'  <rect x="32" y="120" width="208" height="40" rx="8" fill="{BLUE_SOFT}" stroke="{BLUE_MID}" stroke-width="1"/>\n',
        f'  <text x="52" y="145" class="sans" font-size="14" font-weight="700" fill="{BLUE}">Overview</text>\n',
    ]
    nav_items = [
        ("New assessment", 192),
        ("Import dataset", 234),
        ("Configuration", 276),
        ("Run assessment", 318),
        ("Results", 360),
        ("Sensitivity", 402),
    ]
    for label, ny in nav_items:
        parts.append(f'  <text x="52" y="{ny}" class="sans" font-size="14" fill="{SLATE}">{label}</text>\n')
    parts.append(f'  <text x="44" y="458" class="sans" font-size="11.5" font-weight="700" fill="{MUTED}" letter-spacing="1.0">TOOLS &amp; AUDIT</text>\n')
    for label, ny in [("Refined FEA", 494), ("History &amp; Audit", 536), ("Settings", 578)]:
        parts.append(f'  <text x="52" y="{ny}" class="sans" font-size="14" fill="{SLATE}">{label}</text>\n')

    # Main content header
    parts.extend([
        f'  <text x="290" y="114" class="sans" font-size="25" font-weight="800" fill="{INK}">Assessment overview</text>\n',
        f'  <text x="290" y="140" class="sans" font-size="13.5" fill="{SLATE}">Synthetic Demonstration · examples/demo/assessment.json (601 samples)</text>\n',
        # 3 KPI cards with real demo numbers
        f'  <rect x="290" y="166" width="272" height="122" rx="10" fill="{WHITE}" stroke="{BORDER}" stroke-width="1.5"/>\n',
        f'  <text x="312" y="196" class="sans" font-size="12" font-weight="700" fill="{MUTED}" letter-spacing="0.8">HOT-SPOT RANGE (CORRECTED)</text>\n',
        f'  <text x="312" y="242" class="sans" font-size="28" font-weight="800" fill="{INK}">192.95 MPa</text>\n',
        f'  <text x="312" y="268" class="sans" font-size="13" font-weight="600" fill="{BLUE}">Linear IIW · factor 0.9642</text>\n',

        f'  <rect x="582" y="166" width="272" height="122" rx="10" fill="{WHITE}" stroke="{BORDER}" stroke-width="1.5"/>\n',
        f'  <text x="604" y="196" class="sans" font-size="12" font-weight="700" fill="{MUTED}" letter-spacing="0.8">PALMGREN–MINER DAMAGE</text>\n',
        f'  <text x="604" y="242" class="sans" font-size="28" font-weight="800" fill="{INK}">3.74 × 10⁻⁵</text>\n',
        f'  <text x="604" y="268" class="sans" font-size="13" font-weight="600" fill="{TEAL}">48.5 cycles · D &lt; 1 (non-critical)</text>\n',

        f'  <rect x="874" y="166" width="286" height="122" rx="10" fill="{WHITE}" stroke="{BORDER}" stroke-width="1.5"/>\n',
        f'  <text x="896" y="196" class="sans" font-size="12" font-weight="700" fill="{MUTED}" letter-spacing="0.8">QUADRATIC COMPARISON</text>\n',
        f'  <text x="896" y="242" class="sans" font-size="28" font-weight="800" fill="{INK}">199.68 MPa</text>\n',
        f'  <text x="896" y="268" class="sans" font-size="13" font-weight="600" fill="{AMBER}">+3.49% Δσ · D = 4.09 × 10⁻⁵</text>\n',

        # Chart card
        f'  <rect x="290" y="312" width="870" height="316" rx="10" fill="{WHITE}" stroke="{BORDER}" stroke-width="1.5"/>\n',
        f'  <text x="314" y="346" class="sans" font-size="16" font-weight="700" fill="{INK}">Extrapolated hot-spot stress history</text>\n',
        f'  <rect x="850" y="332" width="14" height="4" rx="2" fill="{BLUE}"/>\n',
        f'  <text x="872" y="339" class="sans" font-size="13" font-weight="600" fill="{INK}">Linear IIW</text>\n',
        f'  <rect x="968" y="332" width="14" height="4" rx="2" fill="{TEAL}"/>\n',
        f'  <text x="990" y="339" class="sans" font-size="13" font-weight="600" fill="{INK}">Quadratic IIW</text>\n',
    ])
    # Horizontal gridlines
    for gy in (384, 428, 472, 516, 560):
        parts.append(f'  <line x1="336" y1="{gy}" x2="1126" y2="{gy}" stroke="#E2E8F0" stroke-width="1"/>\n')
    parts.append(f'  <line x1="336" y1="472" x2="1126" y2="472" stroke="#CBD5E1" stroke-width="1.5"/>\n')
    parts.extend([
        f'  <polyline points="336,530 370,446 404,484 438,412 472,492 506,396 540,468 574,544 608,452 642,402 676,478 710,392 744,498 778,536 812,438 846,398 880,466 914,528 948,430 982,400 1016,474 1050,518 1084,424 1126,456" fill="none" stroke="{BLUE}" stroke-width="3.2" stroke-linejoin="round"/>\n',
        f'  <polyline points="336,536 370,452 404,492 438,418 472,498 506,404 540,476 574,552 608,460 642,410 676,486 710,400 744,506 778,544 812,446 846,406 880,474 914,536 948,438 982,408 1016,482 1050,526 1084,432 1126,464" fill="none" stroke="{TEAL}" stroke-width="2.6" stroke-dasharray="7 5" stroke-linejoin="round"/>\n',
        f'  <text x="336" y="592" class="sans" font-size="12.5" fill="{MUTED}">0 s</text>\n',
        f'  <text x="731" y="592" class="sans" font-size="12.5" fill="{MUTED}" text-anchor="middle">Time (30 s · 601 samples)</text>\n',
        f'  <text x="1126" y="592" class="sans" font-size="12.5" fill="{MUTED}" text-anchor="end">30 s</text>\n',
        f'  <text x="314" y="616" class="sans" font-size="11.5" fill="{MUTED}">Illustrative SVG preview populated with recorded synthetic demo CLI metrics (not experimental evidence).</text>\n',
        "</svg>\n",
    ])
    write_svg("docs/assets/readme/desktop-preview.svg", "".join(parts))


def build_welded_joint_concept() -> None:
    w, h = 1120, 540
    # Coordinate system:
    # Weld toe at x = 320, top plate surface y = 260, plate bottom y = 370 (thickness t = 110px)
    # Wait: let's define 1t = 180px horizontally so 0.4t=72, 0.9t=162, 1.0t=180, 1.4t=252, and plate extends to x=320+440=760!
    # That way 1.4t (x=572) is comfortably INSIDE the plate (which ends at x=760), far from the right edge thickness dimension!
    toe_x = 320
    surf_y = 270
    bot_y = 370  # plate thickness visually 100px; horizontal scale 1t = 220px
    t_scale = 220
    plate_end = 780

    x0 = toe_x
    x04 = toe_x + int(round(0.4 * t_scale))   # 408
    x09 = toe_x + int(round(0.9 * t_scale))   # 518
    x10 = toe_x + int(round(1.0 * t_scale))   # 540
    x14 = toe_x + int(round(1.4 * t_scale))   # 628

    parts = [
        svg_header(
            w,
            h,
            "Welded joint — IIW type-a hot-spot reference distances",
            "Engineering schematic of an IIW type-a welded plate joint showing the weld toe at x=0, plate thickness t, reference positions 0.4t, 0.9t, 1.0t, 1.4t, and exact linear and quadratic extrapolation weights.",
        ),
        '    <marker id="dimS" markerWidth="8" markerHeight="8" refX="1" refY="4" orient="auto">\n'
        f'      <polygon points="8,1 0,4 8,7" fill="{SLATE}"/>\n'
        '    </marker>\n'
        '    <marker id="dimE" markerWidth="8" markerHeight="8" refX="7" refY="4" orient="auto">\n'
        f'      <polygon points="0,1 8,4 0,7" fill="{SLATE}"/>\n'
        '    </marker>\n'
        '  </defs>\n',
        f'  <rect x="0" y="0" width="{w}" height="{h}" rx="16" fill="{WHITE}" stroke="{BORDER}" stroke-width="1.5"/>\n',
        # Header
        f'  <text x="44" y="46" class="sans" font-size="24" font-weight="800" fill="{INK}">Welded joint — IIW type-a hot-spot reference distances</text>\n',
        f'  <text x="44" y="72" class="sans" font-size="14" fill="{SLATE}">Surface stress extrapolation back to the weld toe (x = 0) normalized by plate thickness t (conceptual schematic)</text>\n',
        # Main horizontal plate (x=80 to 780, y=270 to 370)
        f'  <rect x="80" y="{surf_y}" width="{plate_end - 80}" height="{bot_y - surf_y}" fill="#F1F5F9" stroke="{INK}" stroke-width="2"/>\n',
        # Vertical stiffener / attachment plate welded onto top (x=200 to 260, y=120 to 270)
        f'  <rect x="200" y="120" width="60" height="{surf_y - 120}" fill="#E2E8F0" stroke="{INK}" stroke-width="2"/>\n',
        # Left & right fillet welds
        f'  <path d="M 200 205 Q 175 246 140 {surf_y} L 200 {surf_y} Z" fill="{TEAL_SOFT}" stroke="{TEAL}" stroke-width="2"/>\n',
        f'  <path d="M 260 205 Q 285 246 {toe_x} {surf_y} L 260 {surf_y} Z" fill="{TEAL_SOFT}" stroke="{TEAL}" stroke-width="2"/>\n',
        # Stress curve sketch above top surface (from x=320 to x=670)
        f'  <path d="M {toe_x} 165 Q 440 206 {x14} 226 L 720 232" fill="none" stroke="{BLUE}" stroke-width="2.6"/>\n',
        f'  <text x="670" y="216" class="sans" font-size="13" font-weight="700" fill="{BLUE}">Surface stress σ(x)</text>\n',
        # Dashed vertical guide lines from surface curve down to dimension axis y=410
        f'  <line x1="{x0}" y1="165" x2="{x0}" y2="412" stroke="{RED}" stroke-width="1.6" stroke-dasharray="4 3"/>\n',
        f'  <line x1="{x04}" y1="196" x2="{x04}" y2="412" stroke="{AMBER}" stroke-width="1.4" stroke-dasharray="4 3"/>\n',
        f'  <line x1="{x09}" y1="215" x2="{x09}" y2="412" stroke="{TEAL}" stroke-width="1.4" stroke-dasharray="4 3"/>\n',
        f'  <line x1="{x10}" y1="218" x2="{x10}" y2="412" stroke="{BLUE}" stroke-width="1.4" stroke-dasharray="4 3"/>\n',
        f'  <line x1="{x14}" y1="226" x2="{x14}" y2="412" stroke="{TEAL}" stroke-width="1.4" stroke-dasharray="4 3"/>\n',
        # Weld toe marker & callout
        f'  <circle cx="{x0}" cy="{surf_y}" r="6" fill="{RED}" stroke="{WHITE}" stroke-width="1.8"/>\n',
        f'  <circle cx="{x0}" cy="165" r="5" fill="{RED}"/>\n',
        f'  <rect x="276" y="106" width="136" height="32" rx="6" fill="{RED_SOFT}" stroke="{RED}" stroke-width="1.2"/>\n',
        f'  <text x="344" y="127" class="sans" font-size="13" font-weight="700" fill="{RED}" text-anchor="middle">Weld toe (x = 0)</text>\n',
        f'  <line x1="320" y1="138" x2="320" y2="160" stroke="{RED}" stroke-width="1.4"/>\n',
        # Surface sampling dots
        f'  <circle cx="{x04}" cy="{surf_y}" r="5" fill="{AMBER}" stroke="{WHITE}" stroke-width="1.4"/>\n',
        f'  <circle cx="{x09}" cy="{surf_y}" r="5" fill="{TEAL}" stroke="{WHITE}" stroke-width="1.4"/>\n',
        f'  <circle cx="{x10}" cy="{surf_y}" r="5" fill="{BLUE}" stroke="{WHITE}" stroke-width="1.4"/>\n',
        f'  <circle cx="{x14}" cy="{surf_y}" r="5" fill="{TEAL}" stroke="{WHITE}" stroke-width="1.4"/>\n',
        # Dimension baseline at y=406 with well-spaced staggered labels for 0.9t and 1.0t!
        f'  <line x1="{x0}" y1="406" x2="{x14 + 36}" y2="406" stroke="{SLATE}" stroke-width="1.5"/>\n',
        f'  <text x="{x0}" y="432" class="mono" font-size="13.5" font-weight="700" fill="{RED}" text-anchor="middle">0</text>\n',
        f'  <text x="{x04}" y="432" class="mono" font-size="13.5" font-weight="700" fill="{AMBER}" text-anchor="middle">0.4t</text>\n',
        # 0.9t and 1.0t are 22px apart (518 vs 540) — stagger vertically or offset labels cleanly!
        f'  <line x1="{x09}" y1="406" x2="{x09 - 14}" y2="424" stroke="{TEAL}" stroke-width="1.2"/>\n',
        f'  <text x="{x09 - 18}" y="440" class="mono" font-size="13.5" font-weight="700" fill="{TEAL}" text-anchor="middle">0.9t</text>\n',
        f'  <line x1="{x10}" y1="406" x2="{x10 + 18}" y2="424" stroke="{BLUE}" stroke-width="1.2"/>\n',
        f'  <text x="{x10 + 22}" y="440" class="mono" font-size="13.5" font-weight="700" fill="{BLUE}" text-anchor="middle">1.0t</text>\n',
        f'  <text x="{x14}" y="432" class="mono" font-size="13.5" font-weight="700" fill="{TEAL}" text-anchor="middle">1.4t</text>\n',
        # Plate thickness dimension t at right end (x=804, completely clear of 1.4t at x=628!)
        f'  <line x1="{plate_end + 8}" y1="{surf_y}" x2="824" y2="{surf_y}" stroke="{SLATE}" stroke-width="1.1"/>\n',
        f'  <line x1="{plate_end + 8}" y1="{bot_y}" x2="824" y2="{bot_y}" stroke="{SLATE}" stroke-width="1.1"/>\n',
        f'  <line x1="808" y1="{surf_y + 4}" x2="808" y2="{bot_y - 4}" stroke="{SLATE}" stroke-width="1.5" marker-start="url(#dimS)" marker-end="url(#dimE)"/>\n',
        f'  <text x="822" y="{(surf_y + bot_y) // 2 + 5}" class="sans" font-size="14" font-weight="700" fill="{INK}">Plate thickness t</text>\n',
        # Right formula summary cards (x=820..1080 or bottom cards) -> Put two crisp cards at bottom y=462..522, OR on right side!
        # Let's place two clean method cards at the right/top-right? Actually bottom full-width cards are super readable!
        # Wait: let's check space: y=456 to y=524 has plenty of room if h=540!
        f'  <rect x="44" y="458" width="504" height="60" rx="10" fill="{BLUE_SOFT}" stroke="{BLUE_MID}" stroke-width="1.2"/>\n',
        f'  <text x="64" y="482" class="sans" font-size="14" font-weight="700" fill="{BLUE}">Linear IIW type-a (0.4t, 1.0t)</text>\n',
        f'  <text x="64" y="504" class="mono" font-size="13" fill="{INK}">σ_hs = (5/3)·σ(0.4t) − (2/3)·σ(1.0t)</text>\n',
        f'  <rect x="572" y="458" width="504" height="60" rx="10" fill="{TEAL_SOFT}" stroke="{TEAL}" stroke-width="1.2"/>\n',
        f'  <text x="592" y="482" class="sans" font-size="14" font-weight="700" fill="{TEAL}">Quadratic IIW type-a (0.4t, 0.9t, 1.4t)</text>\n',
        f'  <text x="592" y="504" class="mono" font-size="13" fill="{INK}">σ_hs = (63/25)·σ(0.4t) − (56/25)·σ(0.9t) + (18/25)·σ(1.4t)</text>\n',
        "</svg>\n",
    ]
    write_svg("docs/assets/illustrations/welded-joint-concept.svg", "".join(parts))


def build_hotspot_extrapolation_concept() -> None:
    w, h = 1120, 520
    # Clean conceptual plot of linear vs quadratic extrapolation to x/t = 0
    ax_x, ax_y, ax_w, ax_h = 110, 108, 650, 320
    # Map x/t in [0, 1.6] -> [ax_x, ax_x + ax_w]
    # Map stress in [80, 190] -> [ax_y + ax_h, ax_y]
    def px(r: float) -> float:
        return ax_x + (r / 1.6) * ax_w

    def py(s: float) -> float:
        return ax_y + ax_h - ((s - 80.0) / 110.0) * ax_h

    # Illustrative quadratic surface field: s(r) = 165 - 52*r + 14*r^2
    def sig(r: float) -> float:
        return 165.0 - 52.0 * r + 14.0 * r * r

    s04, s09, s10, s14 = sig(0.4), sig(0.9), sig(1.0), sig(1.4)
    shs_lin = (5.0 / 3.0) * s04 - (2.0 / 3.0) * s10
    shs_quad = (63.0 / 25.0) * s04 - (56.0 / 25.0) * s09 + (18.0 / 25.0) * s14

    quad_pts = " ".join(
        f"{px(r):.1f},{py(sig(r)):.1f}" for r in [i * 0.05 for i in range(0, 29)]
    )

    parts = [
        svg_header(
            w,
            h,
            "Linear versus quadratic hot-spot extrapolation",
            "Conceptual comparison of IIW linear (0.4t, 1.0t) and quadratic (0.4t, 0.9t, 1.4t) surface stress extrapolation back to the weld toe at x/t = 0.",
        ),
        '  </defs>\n',
        f'  <rect x="0" y="0" width="{w}" height="{h}" rx="16" fill="{WHITE}" stroke="{BORDER}" stroke-width="1.5"/>\n',
        f'  <text x="44" y="46" class="sans" font-size="24" font-weight="800" fill="{INK}">Linear versus quadratic hot-spot extrapolation</text>\n',
        f'  <text x="44" y="72" class="sans" font-size="14" fill="{SLATE}">Conceptual extrapolation back to the weld toe (x/t = 0) · Illustrative values, not FEA output</text>\n',
        f'  <rect x="{ax_x}" y="{ax_y}" width="{ax_w}" height="{ax_h}" fill="{PAPER}" stroke="{BORDER}" stroke-width="1.2"/>\n',
    ]
    # Gridlines
    for tick in [100, 120, 140, 160, 180]:
        yy = py(tick)
        parts.append(f'  <line x1="{ax_x}" y1="{yy:.1f}" x2="{ax_x + ax_w}" y2="{yy:.1f}" stroke="#E2E8F0" stroke-width="1"/>\n')
        parts.append(f'  <text x="{ax_x - 12}" y="{yy + 5:.1f}" class="sans" font-size="13" fill="{SLATE}" text-anchor="end">{tick}</text>\n')
    for rt, rlbl in [(0.0, "0 (toe)"), (0.4, "0.4t"), (0.9, "0.9t"), (1.0, "1.0t"), (1.4, "1.4t")]:
        xx = px(rt)
        parts.append(f'  <line x1="{xx:.1f}" y1="{ax_y}" x2="{xx:.1f}" y2="{ax_y + ax_h}" stroke="#E2E8F0" stroke-width="1"/>\n')
        ty = ax_y + ax_h + (22 if rt != 0.9 else 40)
        parts.append(f'  <text x="{xx:.1f}" y="{ty}" class="mono" font-size="12.5" font-weight="600" fill="{SLATE}" text-anchor="middle">{rlbl}</text>\n')

    # Axes
    parts.extend([
        f'  <line x1="{ax_x}" y1="{ax_y}" x2="{ax_x}" y2="{ax_y + ax_h}" stroke="{INK}" stroke-width="1.8"/>\n',
        f'  <line x1="{ax_x}" y1="{ax_y + ax_h}" x2="{ax_x + ax_w}" y2="{ax_y + ax_h}" stroke="{INK}" stroke-width="1.8"/>\n',
        f'  <text x="36" y="{ax_y + ax_h // 2}" class="sans" font-size="14" font-weight="700" fill="{INK}" text-anchor="middle" transform="rotate(-90 36 {ax_y + ax_h // 2})">Surface stress σ (MPa)</text>\n',
        f'  <text x="{ax_x + ax_w // 2}" y="{ax_y + ax_h + 68}" class="sans" font-size="14" font-weight="700" fill="{INK}" text-anchor="middle">Normalized distance from weld toe, x / t</text>\n',
        # Curves
        f'  <polyline points="{quad_pts}" fill="none" stroke="{TEAL}" stroke-width="3"/>\n',
        f'  <line x1="{px(0):.1f}" y1="{py(shs_lin):.1f}" x2="{px(1.0):.1f}" y2="{py(s10):.1f}" stroke="{BLUE}" stroke-width="2.8" stroke-dasharray="8 5"/>\n',
        # Points
        f'  <circle cx="{px(0.4):.1f}" cy="{py(s04):.1f}" r="6" fill="{BLUE}" stroke="{WHITE}" stroke-width="1.6"/>\n',
        f'  <circle cx="{px(0.9):.1f}" cy="{py(s09):.1f}" r="6" fill="{TEAL}" stroke="{WHITE}" stroke-width="1.6"/>\n',
        f'  <circle cx="{px(1.0):.1f}" cy="{py(s10):.1f}" r="6" fill="{BLUE}" stroke="{WHITE}" stroke-width="1.6"/>\n',
        f'  <circle cx="{px(1.4):.1f}" cy="{py(s14):.1f}" r="6" fill="{TEAL}" stroke="{WHITE}" stroke-width="1.6"/>\n',
        f'  <circle cx="{px(0):.1f}" cy="{py(shs_quad):.1f}" r="6.5" fill="{RED}" stroke="{WHITE}" stroke-width="1.6"/>\n',
        f'  <circle cx="{px(0):.1f}" cy="{py(shs_lin):.1f}" r="6.5" fill="{AMBER}" stroke="{WHITE}" stroke-width="1.6"/>\n',
        # Direct clean callouts on plot
        f'  <text x="{px(0) + 14:.1f}" y="{py(shs_quad) - 10:.1f}" class="sans" font-size="13" font-weight="700" fill="{RED}">σ_hs (quadratic) = {shs_quad:.1f} MPa</text>\n',
        f'  <line x1="{px(0) + 3:.1f}" y1="{py(shs_lin) + 6:.1f}" x2="{px(0.06):.1f}" y2="{py(136):.1f}" stroke="{AMBER}" stroke-width="1.4"/>\n',
        f'  <text x="{px(0.06) + 6:.1f}" y="{py(136) + 4:.1f}" class="sans" font-size="13" font-weight="700" fill="{AMBER}">σ_hs (linear) = {shs_lin:.1f} MPa</text>\n',
        # Right side legend & formula panel (x=790..1084)
        f'  <rect x="792" y="{ax_y}" width="292" height="{ax_h}" rx="12" fill="{PAPER}" stroke="{BORDER}" stroke-width="1.2"/>\n',
        f'  <text x="814" y="{ax_y + 34}" class="sans" font-size="15" font-weight="700" fill="{INK}">Extrapolation methods</text>\n',
        f'  <line x1="814" y1="{ax_y + 68}" x2="854" y2="{ax_y + 68}" stroke="{BLUE}" stroke-width="3" stroke-dasharray="8 5"/>\n',
        f'  <text x="866" y="{ax_y + 73}" class="sans" font-size="14" font-weight="700" fill="{BLUE}">Linear IIW type-a</text>\n',
        f'  <text x="814" y="{ax_y + 98}" class="mono" font-size="12.5" fill="{SLATE}">w = [5/3, −2/3] at 0.4t, 1.0t</text>\n',
        f'  <line x1="814" y1="{ax_y + 142}" x2="854" y2="{ax_y + 142}" stroke="{TEAL}" stroke-width="3"/>\n',
        f'  <text x="866" y="{ax_y + 147}" class="sans" font-size="14" font-weight="700" fill="{TEAL}">Quadratic IIW type-a</text>\n',
        f'  <text x="814" y="{ax_y + 172}" class="mono" font-size="12.5" fill="{SLATE}">w = [63/25, −56/25, 18/25]</text>\n',
        f'  <text x="814" y="{ax_y + 194}" class="mono" font-size="12.5" fill="{SLATE}">at 0.4t, 0.9t, 1.4t</text>\n',
        f'  <line x1="814" y1="{ax_y + 222}" x2="1062" y2="{ax_y + 222}" stroke="{BORDER}" stroke-width="1"/>\n',
        f'  <text x="814" y="{ax_y + 250}" class="sans" font-size="13" font-weight="700" fill="{INK}">Key invariant</text>\n',
        f'  <text x="814" y="{ax_y + 274}" class="sans" font-size="13" fill="{SLATE}">Weights sum exactly to 1.0</text>\n',
        f'  <text x="814" y="{ax_y + 296}" class="sans" font-size="13" fill="{SLATE}">Evaluated at every time step</text>\n',
        "</svg>\n",
    ])
    write_svg("docs/assets/illustrations/hotspot-extrapolation-concept.svg", "".join(parts))


if __name__ == "__main__":
    build_project_hero()
    build_assessment_pipeline()
    build_desktop_preview()
    build_welded_joint_concept()
    build_hotspot_extrapolation_concept()
