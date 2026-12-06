#!/usr/bin/env python3
"""Generate pure, crisp, accessible scientific SVG plots for HSA-UQ.

Directly computes SVG vector geometry and real <text> elements from verified
repository data sources—eliminating Matplotlib tspan overlap/collapse bugs
and ensuring legible typography on both GitHub light and dark themes.

Data sources:
  - datasets/synthetic/demo_stress_history.csv (601 samples)
  - examples/demo/assessment.json
  - hsa-uq-cli run output (results.json)
  - docs/visualization/source/refined_fea_assessment.json
  - docs/engineering/PERFORMANCE_RESULTS.md
"""

from __future__ import annotations

import argparse
import csv
import json
import math
import re
import shutil
import subprocess
import tempfile
from pathlib import Path
from typing import Dict, Iterable, List, Sequence, Tuple
from xml.sax.saxutils import escape

ROOT = Path(__file__).resolve().parents[3]
OUT = ROOT / "docs" / "assets" / "scientific"
CONFIG = ROOT / "examples" / "demo" / "assessment.json"
CSV_PATH = ROOT / "datasets" / "synthetic" / "demo_stress_history.csv"
REFINED_FEA_PATH = ROOT / "docs" / "visualization" / "source" / "refined_fea_assessment.json"
PERF_PATH = ROOT / "docs" / "engineering" / "PERFORMANCE_RESULTS.md"

FONT = "Segoe UI, Roboto, Noto Sans, Arial, sans-serif"
MONO = "Consolas, Cascadia Code, Liberation Mono, monospace"

INK = "#0F172A"
SLATE = "#475569"
MUTED = "#64748B"
BLUE = "#1E567A"
TEAL = "#0F766E"
AMBER = "#9A6700"
PURPLE = "#6D28D9"
RED = "#B91C1C"
GRID = "#E2E8F0"
PAPER = "#F8FAFC"
BORDER = "#CBD5E1"
WHITE = "#FFFFFF"


def sup_exp(val: float) -> str:
    """Format powers of 10 cleanly with Unicode superscripts."""
    exp = round(math.log10(val))
    if abs(val - 10 ** exp) / max(val, 1e-30) < 1e-6:
        trans = str.maketrans("-0123456789", "⁻⁰¹²³⁴⁵⁶⁷⁸⁹")
        return "10" + str(exp).translate(trans)
    return f"{val:g}"


class PlotSVG:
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
            f'  </defs>\n'
            f'  <rect x="0" y="0" width="{w}" height="{h}" rx="16" fill="{WHITE}" stroke="{BORDER}" stroke-width="1.5"/>\n'
        ]

    def add(self, s: str) -> None:
        self.parts.append(s)

    def header(self, title: str, subtitle: str) -> None:
        self.add(f'  <text x="44" y="44" class="sans" font-size="24" font-weight="800" fill="{INK}">{escape(title)}</text>\n')
        self.add(f'  <text x="44" y="70" class="sans" font-size="14" fill="{SLATE}">{escape(subtitle)}</text>\n')

    def provenance(self, lines: Sequence[str], y_start: int | None = None) -> None:
        y0 = y_start if y_start is not None else self.h - 22 - (len(lines) - 1) * 18
        for i, line in enumerate(lines):
            self.add(f'  <text x="44" y="{y0 + i * 18}" class="sans" font-size="12.5" fill="{MUTED}">{escape(line)}</text>\n')

    def save(self, filename: str, alias: str | None = None) -> None:
        OUT.mkdir(parents=True, exist_ok=True)
        text = "".join(self.parts) + "</svg>\n"
        out_path = OUT / f"{filename}.svg"
        out_path.write_text(text, encoding="utf-8")
        print(f"wrote {out_path.relative_to(ROOT)}")
        if alias:
            alias_path = OUT / f"{alias}.svg"
            shutil.copyfile(out_path, alias_path)
            print(f"wrote {alias_path.relative_to(ROOT)} (alias)")


# ---------------------------------------------------------------------------
# Data loading
# ---------------------------------------------------------------------------
def load_history() -> Dict[str, List[float]]:
    cols: Dict[str, List[float]] = {
        "time_s": [],
        "sigma_0p4t_mpa": [],
        "sigma_0p9t_mpa": [],
        "sigma_1p0t_mpa": [],
        "sigma_1p4t_mpa": [],
    }
    with open(CSV_PATH, newline="", encoding="utf-8") as f:
        for row in csv.DictReader(f):
            for k in cols:
                cols[k].append(float(row[k]))
    return cols


def load_results(cli: Path) -> dict:
    with tempfile.TemporaryDirectory(prefix="hsa-uq-viz-") as td:
        out_dir = Path(td) / "out"
        proc = subprocess.run(
            [str(cli), "run", str(CONFIG), "--out", str(out_dir)],
            cwd=ROOT,
            capture_output=True,
            text=True,
            check=False,
        )
        if proc.returncode != 0:
            raise RuntimeError(f"CLI failed:\n{proc.stdout}\n{proc.stderr}")
        return json.loads((out_dir / "results.json").read_text(encoding="utf-8"))


def load_performance() -> List[dict]:
    rows = []
    for line in PERF_PATH.read_text(encoding="utf-8").splitlines():
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        if len(cells) != 5 or not re.fullmatch(r"[\d,]+", cells[0]):
            continue
        vals = [float(c.replace(",", "")) for c in cells]
        rows.append(
            {
                "samples": vals[0],
                "before_s": vals[1],
                "after_s": vals[2],
                "before_rate": vals[3],
                "after_rate": vals[4],
            }
        )
    return rows


# ---------------------------------------------------------------------------
# Helpers for clean axes
# ---------------------------------------------------------------------------
def draw_grid_axes(
    svg: PlotSVG,
    ax_x: float,
    ax_y: float,
    ax_w: float,
    ax_h: float,
    xticks: List[Tuple[float, str]],
    yticks: List[Tuple[float, str]],
    xlabel: str,
    ylabel: str,
    panel_title: str = "",
) -> None:
    if panel_title:
        svg.add(f'  <text x="{ax_x}" y="{ax_y - 12}" class="sans" font-size="16" font-weight="700" fill="{INK}">{escape(panel_title)}</text>\n')
    svg.add(f'  <rect x="{ax_x}" y="{ax_y}" width="{ax_w}" height="{ax_h}" fill="{PAPER}" stroke="{BORDER}" stroke-width="1.2"/>\n')
    for frac, lbl in yticks:
        yy = ax_y + ax_h - frac * ax_h
        svg.add(f'  <line x1="{ax_x}" y1="{yy:.1f}" x2="{ax_x + ax_w}" y2="{yy:.1f}" stroke="{GRID}" stroke-width="1"/>\n')
        svg.add(f'  <text x="{ax_x - 10}" y="{yy + 4.5:.1f}" class="sans" font-size="13" fill="{SLATE}" text-anchor="end">{escape(lbl)}</text>\n')
    for frac, lbl in xticks:
        xx = ax_x + frac * ax_w
        svg.add(f'  <line x1="{xx:.1f}" y1="{ax_y}" x2="{xx:.1f}" y2="{ax_y + ax_h}" stroke="{GRID}" stroke-width="1"/>\n')
        svg.add(f'  <text x="{xx:.1f}" y="{ax_y + ax_h + 22}" class="sans" font-size="13" fill="{SLATE}" text-anchor="middle">{escape(lbl)}</text>\n')
    svg.add(f'  <line x1="{ax_x}" y1="{ax_y}" x2="{ax_x}" y2="{ax_y + ax_h}" stroke="{INK}" stroke-width="1.6"/>\n')
    svg.add(f'  <line x1="{ax_x}" y1="{ax_y + ax_h}" x2="{ax_x + ax_w}" y2="{ax_y + ax_h}" stroke="{INK}" stroke-width="1.6"/>\n')
    if ylabel:
        svg.add(
            f'  <text x="{ax_x - 62}" y="{ax_y + ax_h / 2:.1f}" class="sans" font-size="14" font-weight="700" fill="{INK}" '
            f'text-anchor="middle" transform="rotate(-90 {ax_x - 62} {ax_y + ax_h / 2:.1f})">{escape(ylabel)}</text>\n'
        )
    if xlabel:
        svg.add(
            f'  <text x="{ax_x + ax_w / 2:.1f}" y="{ax_y + ax_h + 50}" class="sans" font-size="14" font-weight="700" fill="{INK}" '
            f'text-anchor="middle">{escape(xlabel)}</text>\n'
        )


def downsample_points(xs: Sequence[float], ys: Sequence[float], max_pts: int = 320) -> List[Tuple[float, float]]:
    if len(xs) <= max_pts:
        return list(zip(xs, ys))
    step = (len(xs) - 1) / (max_pts - 1)
    return [(xs[round(i * step)], ys[round(i * step)]) for i in range(max_pts)]


# ---------------------------------------------------------------------------
# Plots
# ---------------------------------------------------------------------------
def plot_01_reference_histories(data: Dict[str, List[float]]) -> None:
    svg = PlotSVG(
        1180,
        600,
        "Sampled reference-point histories",
        "Four sampled reference-point stress histories (0.4t, 0.9t, 1.0t, 1.4t) from the synthetic demonstration CSV.",
    )
    svg.header(
        "Sampled reference-point stress histories",
        "Synthetic demonstration dataset (601 samples, 0–30 s) sampled at four normalized distances",
    )

    ax_x, ax_y, ax_w, ax_h = 104, 134, 1020, 344
    time = data["time_s"]
    t_min, t_max = min(time), max(time)
    s_min, s_max = -80.0, 80.0

    yticks = [((v - s_min) / (s_max - s_min), f"{v:g}") for v in [-80, -40, 0, 40, 80]]
    xticks = [((t - t_min) / (t_max - t_min), f"{t:g}") for t in [0, 5, 10, 15, 20, 25, 30]]
    draw_grid_axes(svg, ax_x, ax_y, ax_w, ax_h, xticks, yticks, "Time (s)", "Stress (MPa)")

    # Zero line
    y0 = ax_y + ax_h - ((0 - s_min) / (s_max - s_min)) * ax_h
    svg.add(f'  <line x1="{ax_x}" y1="{y0:.1f}" x2="{ax_x + ax_w}" y2="{y0:.1f}" stroke="{MUTED}" stroke-width="1.2"/>\n')

    series = [
        ("sigma_0p4t_mpa", "0.4t", BLUE, ""),
        ("sigma_0p9t_mpa", "0.9t", TEAL, ""),
        ("sigma_1p0t_mpa", "1.0t", AMBER, "6 4"),
        ("sigma_1p4t_mpa", "1.4t", PURPLE, ""),
    ]
    # Legend cleanly above plot
    lx = ax_x + 480
    for key, label, col, dash in series:
        pts = downsample_points(time, data[key])
        poly = " ".join(
            f"{ax_x + ((t - t_min) / (t_max - t_min)) * ax_w:.1f},{ax_y + ax_h - ((v - s_min) / (s_max - s_min)) * ax_h:.1f}"
            for t, v in pts
        )
        d = f' stroke-dasharray="{dash}"' if dash else ""
        svg.add(f'  <polyline points="{poly}" fill="none" stroke="{col}" stroke-width="2.2"{d} stroke-linejoin="round"/>\n')
        svg.add(f'  <line x1="{lx}" y1="108" x2="{lx + 24}" y2="108" stroke="{col}" stroke-width="3"{d}/>\n')
        svg.add(f'  <text x="{lx + 32}" y="113" class="sans" font-size="13.5" font-weight="700" fill="{INK}">{label}</text>\n')
        lx += 116

    svg.provenance([
        "Source: datasets/synthetic/demo_stress_history.csv (601 samples). Analytical synthetic surface field; not FEA output or experimental evidence."
    ])
    svg.save("01-hotspot-reference-distances", alias="synthetic-reference-histories")


def plot_02_extrapolated_histories(data: Dict[str, List[float]]) -> None:
    svg = PlotSVG(
        1180,
        740,
        "Extrapolated hot-spot stress histories",
        "Linear IIW (0.4t, 1.0t) and quadratic IIW (0.4t, 0.9t, 1.4t) hot-spot histories computed with exact weights, plus their sample-by-sample difference.",
    )
    svg.header(
        "Extrapolated hot-spot stress histories (uncorrected)",
        "Exact IIW linear weights (5/3, −2/3) vs quadratic weights (63/25, −56/25, 18/25) on the synthetic demo",
    )

    time = data["time_s"]
    linear = [(5.0 / 3.0) * n - (2.0 / 3.0) * f for n, f in zip(data["sigma_0p4t_mpa"], data["sigma_1p0t_mpa"])]
    quad = [
        (63.0 / 25.0) * n - (56.0 / 25.0) * m + (18.0 / 25.0) * f
        for n, m, f in zip(data["sigma_0p4t_mpa"], data["sigma_0p9t_mpa"], data["sigma_1p4t_mpa"])
    ]
    diff = [q - l for q, l in zip(quad, linear)]

    t_min, t_max = min(time), max(time)
    ax_x, ax_w = 108, 1020

    # Top panel
    ax1_y, ax1_h = 136, 250
    s_min, s_max = -120.0, 120.0
    yticks1 = [((v - s_min) / (s_max - s_min), f"{v:g}") for v in [-100, -50, 0, 50, 100]]
    xticks = [((t - t_min) / (t_max - t_min), f"{t:g}") for t in [0, 5, 10, 15, 20, 25, 30]]
    draw_grid_axes(svg, ax_x, ax1_y, ax_w, ax1_h, xticks, yticks1, "", "Hot-spot stress (MPa)", "Extrapolated history")

    # Zero line
    z1 = ax1_y + ax1_h - ((0 - s_min) / (s_max - s_min)) * ax1_h
    svg.add(f'  <line x1="{ax_x}" y1="{z1:.1f}" x2="{ax_x + ax_w}" y2="{z1:.1f}" stroke="{MUTED}" stroke-width="1.2"/>\n')

    # Legend cleanly placed right-aligned above panel 1
    svg.add(f'  <line x1="650" y1="122" x2="682" y2="122" stroke="{BLUE}" stroke-width="3"/>\n')
    svg.add(f'  <text x="690" y="127" class="sans" font-size="13.5" font-weight="700" fill="{INK}">Linear IIW (0.4t, 1.0t)</text>\n')
    svg.add(f'  <line x1="882" y1="122" x2="914" y2="122" stroke="{TEAL}" stroke-width="2.6" stroke-dasharray="7 4"/>\n')
    svg.add(f'  <text x="922" y="127" class="sans" font-size="13.5" font-weight="700" fill="{INK}">Quadratic (0.4t, 0.9t, 1.4t)</text>\n')

    pts_lin = downsample_points(time, linear, 400)
    pts_quad = downsample_points(time, quad, 400)
    poly_lin = " ".join(f"{ax_x + ((t - t_min)/(t_max - t_min))*ax_w:.1f},{ax1_y + ax1_h - ((v - s_min)/(s_max - s_min))*ax1_h:.1f}" for t, v in pts_lin)
    poly_quad = " ".join(f"{ax_x + ((t - t_min)/(t_max - t_min))*ax_w:.1f},{ax1_y + ax1_h - ((v - s_min)/(s_max - s_min))*ax1_h:.1f}" for t, v in pts_quad)
    svg.add(f'  <polyline points="{poly_lin}" fill="none" stroke="{BLUE}" stroke-width="2.5" stroke-linejoin="round"/>\n')
    svg.add(f'  <polyline points="{poly_quad}" fill="none" stroke="{TEAL}" stroke-width="2.2" stroke-dasharray="7 4" stroke-linejoin="round"/>\n')

    # Bottom panel: Difference
    ax2_y, ax2_h = 456, 178
    d_min, d_max = -6.0, 6.0
    yticks2 = [((v - d_min) / (d_max - d_min), f"{v:g}") for v in [-4, -2, 0, 2, 4]]
    draw_grid_axes(svg, ax_x, ax2_y, ax_w, ax2_h, xticks, yticks2, "Time (s)", "Δσ (MPa)", "Quadratic minus linear residual (±4.8 MPa)")
    z2 = ax2_y + ax2_h - ((0 - d_min) / (d_max - d_min)) * ax2_h
    svg.add(f'  <line x1="{ax_x}" y1="{z2:.1f}" x2="{ax_x + ax_w}" y2="{z2:.1f}" stroke="{MUTED}" stroke-width="1.2"/>\n')
    pts_diff = downsample_points(time, diff, 400)
    poly_diff = " ".join(f"{ax_x + ((t - t_min)/(t_max - t_min))*ax_w:.1f},{ax2_y + ax2_h - ((v - d_min)/(d_max - d_min))*ax2_h:.1f}" for t, v in pts_diff)
    svg.add(f'  <polyline points="{poly_diff}" fill="none" stroke="{AMBER}" stroke-width="2.2" stroke-linejoin="round"/>\n')

    svg.provenance([
        "Source: demo_stress_history.csv; exact weights 5/3, −2/3 & 63/25, −56/25, 18/25 (no thickness scaling)."
    ])
    svg.save("02-extrapolated-histories", alias="extrapolated-hot-spot-histories")


def plot_03_rainflow_bins(results: dict) -> None:
    svg = PlotSVG(
        1180,
        580,
        "Rainflow cycle bins by extrapolation method",
        "Cycle counts versus stress range (log scale) for the linear and quadratic demonstration assessments using thesis_four_point.",
    )
    svg.header(
        "Rainflow cycle bins from the synthetic demonstration",
        "Convention: thesis_four_point (full cycle = 1.0, residual half-cycle = 0.5)",
    )

    methods = results["methods"]
    all_r = [b["range_mpa"] for m in methods for b in m["rainflow"]["bins"]]
    all_c = [b["cycles"] for m in methods for b in m["rainflow"]["bins"]]
    r_min_log, r_max_log = math.log10(min(all_r) * 0.8), math.log10(max(all_r) * 1.15)
    c_max = max(all_c) * 1.15

    panels = [
        (100, methods[0], BLUE, f"Linear IIW ({methods[0]['rainflow']['total_cycles']:g} cycles)"),
        (648, methods[1], TEAL, f"Quadratic IIW ({methods[1]['rainflow']['total_cycles']:g} cycles)"),
    ]
    ax_w, ax_h, ax_y = 476, 332, 134

    xt_vals = [10, 20, 50, 100, 200]
    xticks = [
        ((math.log10(v) - r_min_log) / (r_max_log - r_min_log), f"{v}")
        for v in xt_vals
        if r_min_log <= math.log10(v) <= r_max_log
    ]
    yt_vals = [0, 2, 4, 6, 8]
    yticks = [(v / c_max, f"{v:g}") for v in yt_vals if v <= c_max]

    for ax_x, m, col, title in panels:
        draw_grid_axes(svg, ax_x, ax_y, ax_w, ax_h, xticks, yticks, "Stress range Δσ (MPa, log scale)", "Cycle count" if ax_x == 100 else "", title)
        for b in m["rainflow"]["bins"]:
            xx = ax_x + ((math.log10(b["range_mpa"]) - r_min_log) / (r_max_log - r_min_log)) * ax_w
            yy = ax_y + ax_h - (b["cycles"] / c_max) * ax_h
            svg.add(f'  <line x1="{xx:.1f}" y1="{ax_y + ax_h}" x2="{xx:.1f}" y2="{yy:.1f}" stroke="{col}" stroke-width="2" stroke-opacity="0.35"/>\n')
            svg.add(f'  <circle cx="{xx:.1f}" cy="{yy:.1f}" r="5.5" fill="{col}" stroke="{WHITE}" stroke-width="1.3"/>\n')

    svg.provenance([
        "Source: CLI AssessmentService output for examples/demo/assessment.json. Deterministic synthetic demonstration; not measured loading."
    ])
    svg.save("03-rainflow-bins")


def plot_04_miner_contributions(results: dict) -> None:
    svg = PlotSVG(
        1180,
        640,
        "Per-bin Palmgren-Miner damage contributions",
        "Non-zero Palmgren-Miner damage contributions n_k / N_k (log scale) for every contributing stress-range bin in linear and quadratic assessments.",
    )
    svg.header(
        "Non-zero Palmgren–Miner damage contributions",
        "Per-bin damage n_k / N_k (log scale) · Ranges below cut-off Δσ_L = 33.2 MPa contribute zero damage",
    )

    methods = results["methods"]
    # Align bins side by side cleanly in two panels
    panels = [
        (140, methods[0], BLUE, f"Linear IIW (D = {methods[0]['damage']['total_damage']:.3e})"),
        (680, methods[1], TEAL, f"Quadratic IIW (D = {methods[1]['damage']['total_damage']:.3e})"),
    ]
    all_vals = [b["contribution"] for m in methods for b in m["damage"]["per_bin"] if b.get("contribution", 0) > 0]
    v_min_log = math.floor(math.log10(min(all_vals))) - 0.3
    v_max_log = math.ceil(math.log10(max(all_vals))) + 0.3

    ax_w, ax_h, ax_y = 440, 386, 134
    xt_exps = list(range(int(math.floor(v_min_log)), int(math.ceil(v_max_log)) + 1))
    xticks = [
        ((e - v_min_log) / (v_max_log - v_min_log), sup_exp(10.0 ** e))
        for e in xt_exps
        if v_min_log <= e <= v_max_log
    ]

    for ax_x, m, col, title in panels:
        contrib = sorted(
            [b for b in m["damage"]["per_bin"] if b.get("contribution", 0) > 0],
            key=lambda b: b["range_mpa"],
        )
        draw_grid_axes(svg, ax_x, ax_y, ax_w, ax_h, xticks, [], "Damage n / N (log scale)", "", title)
        n = len(contrib)
        row_h = ax_h / max(n, 1)
        bar_h = min(22.0, row_h * 0.68)
        for i, b in enumerate(contrib):
            cy = ax_y + ax_h - (i + 0.5) * row_h
            frac = (math.log10(b["contribution"]) - v_min_log) / (v_max_log - v_min_log)
            bw = max(4.0, frac * ax_w)
            svg.add(f'  <rect x="{ax_x}" y="{cy - bar_h / 2:.1f}" width="{bw:.1f}" height="{bar_h:.1f}" rx="3" fill="{col}"/>\n')
            svg.add(f'  <text x="{ax_x - 8}" y="{cy + 4:.1f}" class="sans" font-size="11.5" fill="{SLATE}" text-anchor="end">{b["range_mpa"]:.1f} MPa</text>\n')

    svg.provenance([
        "Source: CLI AssessmentService per-bin output for examples/demo/assessment.json. D ≥ 1 is a design criticality index, not a physical failure threshold."
    ])
    svg.save("04-miner-contributions")


def plot_05_sensitivity(results: dict) -> None:
    svg = PlotSVG(
        1180,
        600,
        "Reference-distance sensitivity",
        "Deterministic hot-spot stress range and Miner damage pairs from linear and quadratic reference-distance sweeps, with nominal settings marked.",
    )
    svg.header(
        "Reference-distance sensitivity (deterministic sweeps)",
        "Sampled position perturbations around nominal IIW distances; diamonds mark nominal settings",
    )

    robs = results["robustness"][:2]
    all_x = [s["hot_spot_range_mpa"] for r in robs for s in r["samples"]]
    all_y = [s["damage"] * 1e5 for r in robs for s in r["samples"]]
    x_min, x_max = math.floor(min(all_x)) - 0.5, math.ceil(max(all_x)) + 0.5
    y_min, y_max = math.floor(min(all_y) * 10) / 10 - 0.05, math.ceil(max(all_y) * 10) / 10 + 0.05

    ax_x, ax_y, ax_w, ax_h = 108, 134, 1016, 344
    xticks = [((v - x_min) / (x_max - x_min), f"{v:g}") for v in range(int(math.ceil(x_min)), int(math.floor(x_max)) + 1, 2)]
    yticks = [((v - y_min) / (y_max - y_min), f"{v:.1f}") for v in [3.7, 3.8, 3.9, 4.0, 4.1, 4.2] if y_min <= v <= y_max]
    draw_grid_axes(svg, ax_x, ax_y, ax_w, ax_h, xticks, yticks, "Corrected hot-spot stress range (MPa)", "Miner damage (×10⁻⁵)")

    # Legend cleanly above top-right of plot
    lx = 620
    for r, col, lbl in zip(robs, [BLUE, TEAL], ["Linear IIW study", "Quadratic IIW study"]):
        samples = r["samples"]
        svg.add(f'  <circle cx="{lx}" cy="108" r="5" fill="{col}"/>\n')
        svg.add(f'  <text x="{lx + 14}" y="113" class="sans" font-size="13.5" font-weight="700" fill="{INK}">{lbl} ({len(samples)} samples)</text>\n')
        lx += 245
        for s in samples:
            xx = ax_x + ((s["hot_spot_range_mpa"] - x_min) / (x_max - x_min)) * ax_w
            yy = ax_y + ax_h - ((s["damage"] * 1e5 - y_min) / (y_max - y_min)) * ax_h
            if s.get("nominal"):
                pts = f"{xx:.1f},{yy - 8:.1f} {xx + 8:.1f},{yy:.1f} {xx:.1f},{yy + 8:.1f} {xx - 8:.1f},{yy:.1f}"
                svg.add(f'  <polygon points="{pts}" fill="{col}" stroke="{INK}" stroke-width="1.8"/>\n')
            else:
                svg.add(f'  <circle cx="{xx:.1f}" cy="{yy:.1f}" r="5" fill="{col}" fill-opacity="0.78" stroke="{WHITE}" stroke-width="1"/>\n')

    svg.provenance([
        "Source: AssessmentService robustness output for examples/demo/assessment.json. Deterministic sensitivity samples, not probabilistic uncertainty bounds."
    ])
    svg.save("05-reference-distance-sensitivity", alias="reference-distance-sensitivity")


def plot_06_sn_curve(cfg: dict) -> None:
    params = cfg["s_n"]
    fat = float(params["fatigue_class_mpa"])
    m1 = float(params["m1"])
    m2 = float(params["m2"])
    n_c = float(params["N_C"])
    n_knee = float(params["N_knee"])
    n_cut = float(params["N_cut"])

    sigma_d = fat * (n_c / n_knee) ** (1.0 / m1)
    sigma_l = sigma_d * (n_knee / n_cut) ** (1.0 / m2)
    c1 = (fat ** m1) * n_c
    c2 = (sigma_d ** m2) * n_knee

    svg = PlotSVG(
        1180,
        620,
        "Configured variable-amplitude IIW FAT-class S-N curve",
        "Log-log IIW FAT 90 variable-amplitude S-N curve showing primary slope m1=3, secondary slope m2=5, knee stress 52.6 MPa, and cut-off stress 33.2 MPa.",
    )
    svg.header(
        "Configured variable-amplitude IIW FAT-class S-N curve",
        f"FAT {fat:g} MPa · m₁ = {m1:g} · m₂ = {m2:g} · N_C = {sup_exp(n_c)} · N_knee = {sup_exp(n_knee)} · N_cut = {sup_exp(n_cut)}",
    )

    ax_x, ax_y, ax_w, ax_h = 112, 134, 1004, 360
    x_min_s, x_max_s = 18.0, 220.0
    y_min_n, y_max_n = 2e5, 2e8
    lx0, lx1 = math.log10(x_min_s), math.log10(x_max_s)
    ly0, ly1 = math.log10(y_min_n), math.log10(y_max_n)

    def px(s: float) -> float:
        return ax_x + ((math.log10(s) - lx0) / (lx1 - lx0)) * ax_w

    def py(n: float) -> float:
        return ax_y + ax_h - ((math.log10(n) - ly0) / (ly1 - ly0)) * ax_h

    xticks = [((math.log10(v) - lx0) / (lx1 - lx0), f"{v}") for v in [20, 30, 40, 50, 60, 80, 100, 150, 200]]
    yticks = [((math.log10(v) - ly0) / (ly1 - ly0), sup_exp(v)) for v in [1e6, 1e7, 1e8]]
    draw_grid_axes(svg, ax_x, ax_y, ax_w, ax_h, xticks, yticks, "Stress range Δσ (MPa, log scale)", "Cycles to failure N (log scale)")

    # Cut-off non-damaging shaded region
    x_cut = px(sigma_l)
    x_knee = px(sigma_d)
    svg.add(f'  <rect x="{ax_x}" y="{ax_y}" width="{x_cut - ax_x:.1f}" height="{ax_h}" fill="#E2E8F0" fill-opacity="0.48"/>\n')
    svg.add(f'  <text x="{(ax_x + x_cut) / 2:.1f}" y="{ax_y + 42}" class="sans" font-size="12.5" font-weight="700" fill="{SLATE}" text-anchor="middle">Below cut-off</text>\n')
    svg.add(f'  <text x="{(ax_x + x_cut) / 2:.1f}" y="{ax_y + 60}" class="sans" font-size="12" fill="{MUTED}" text-anchor="middle">(zero damage)</text>\n')

    # Vertical guides at cut-off and knee
    svg.add(f'  <line x1="{x_cut:.1f}" y1="{ax_y}" x2="{x_cut:.1f}" y2="{ax_y + ax_h}" stroke="{AMBER}" stroke-width="1.8" stroke-dasharray="4 4"/>\n')
    svg.add(f'  <line x1="{x_knee:.1f}" y1="{ax_y}" x2="{x_knee:.1f}" y2="{ax_y + ax_h}" stroke="{SLATE}" stroke-width="1.6" stroke-dasharray="6 4"/>\n')

    # Primary and secondary branches
    s_top = min(x_max_s * 0.95, (c1 / y_min_n) ** (1.0 / m1))
    svg.add(f'  <line x1="{px(s_top):.1f}" y1="{py(c1 * s_top ** (-m1)):.1f}" x2="{px(sigma_d):.1f}" y2="{py(n_knee):.1f}" stroke="{BLUE}" stroke-width="3.4"/>\n')
    svg.add(f'  <line x1="{px(sigma_d):.1f}" y1="{py(n_knee):.1f}" x2="{px(sigma_l):.1f}" y2="{py(n_cut):.1f}" stroke="{TEAL}" stroke-width="3.4"/>\n')

    # Key points: FAT 90, Knee, Cut-off
    for sx, ny, col in [(fat, n_c, BLUE), (sigma_d, n_knee, SLATE), (sigma_l, n_cut, AMBER)]:
        svg.add(f'  <circle cx="{px(sx):.1f}" cy="{py(ny):.1f}" r="5.5" fill="{col}" stroke="{WHITE}" stroke-width="1.6"/>\n')

    # Clean non-overlapping callouts
    svg.add(f'  <text x="{px(sigma_l) + 14:.1f}" y="{py(n_cut) - 6:.1f}" class="sans" font-size="14" font-weight="700" fill="{AMBER}">Cut-off Δσ_L = {sigma_l:.1f} MPa (N = 10⁸)</text>\n')
    svg.add(f'  <text x="{px(sigma_d) + 16:.1f}" y="{py(n_knee) - 14:.1f}" class="sans" font-size="14" font-weight="700" fill="{INK}">Knee Δσ_D = {sigma_d:.1f} MPa (N = 10⁷)</text>\n')
    svg.add(f'  <text x="{px(fat) + 16:.1f}" y="{py(n_c) - 10:.1f}" class="sans" font-size="14" font-weight="700" fill="{BLUE}">FAT = {fat:g} MPa (N_C = 2×10⁶)</text>\n')

    # Clean legend box in top-right inside plot
    svg.add(f'  <rect x="{ax_x + ax_w - 284}" y="{ax_y + 18}" width="266" height="72" rx="8" fill="{WHITE}" stroke="{BORDER}" stroke-width="1.2"/>\n')
    svg.add(f'  <line x1="{ax_x + ax_w - 266}" y1="{ax_y + 42}" x2="{ax_x + ax_w - 234}" y2="{ax_y + 42}" stroke="{BLUE}" stroke-width="3.2"/>\n')
    svg.add(f'  <text x="{ax_x + ax_w - 224}" y="{ax_y + 47}" class="sans" font-size="13.5" font-weight="700" fill="{INK}">Primary branch (m₁ = {m1:g})</text>\n')
    svg.add(f'  <line x1="{ax_x + ax_w - 266}" y1="{ax_y + 68}" x2="{ax_x + ax_w - 234}" y2="{ax_y + 68}" stroke="{TEAL}" stroke-width="3.2"/>\n')
    svg.add(f'  <text x="{ax_x + ax_w - 224}" y="{ax_y + 73}" class="sans" font-size="13.5" font-weight="700" fill="{INK}">Secondary VA branch (m₂ = {m2:g})</text>\n')

    svg.provenance([
        "Source: examples/demo/assessment.json & src/domain/sn_curve.cpp. Below Δσ_L, variable-amplitude damage is not accumulated."
    ])
    svg.save("06-configured-sn-curve", alias="configured-variable-amplitude-sn-curve")


def plot_07_refined_fea(cases: List[dict]) -> None:
    svg = PlotSVG(
        1180,
        590,
        "Refined finite-element case results",
        "Comparison of two locally completed Gmsh/CalculiX geometry variants (fillet vs no fillet) for hot-spot stress range and Miner damage.",
    )
    svg.header(
        "Two locally completed refined FEA geometry variants",
        "Gmsh 4.15.2 → CalculiX ccx_i8 2.23 (C3D20R) → 570-sample proportional scaling → CLI AssessmentService",
    )

    ax_w, ax_h, ax_y = 436, 316, 136
    # Left panel: Stress range; Right panel: Miner damage
    s_max = 300.0
    d_max = 3.6  # x10^-4
    draw_grid_axes(svg, 110, ax_y, ax_w, ax_h, [], [(v / s_max, f"{v}") for v in [0, 50, 100, 150, 200, 250, 300]], "", "Hot-spot stress range (MPa)", "Hot-spot stress range")
    draw_grid_axes(svg, 686, ax_y, ax_w, ax_h, [], [(v / d_max, f"{v:.1f}") for v in [0.0, 1.0, 2.0, 3.0]], "", "Miner damage (×10⁻⁴)", "Miner damage")

    colors = [BLUE, TEAL]
    xs_pos = [0.30, 0.70]
    bar_w = 112
    for c, col, xf in zip(cases, colors, xs_pos):
        # Left bar
        cx1 = 110 + xf * ax_w
        bh1 = (c["hot_spot_range_mpa"] / s_max) * ax_h
        svg.add(f'  <rect x="{cx1 - bar_w / 2:.1f}" y="{ax_y + ax_h - bh1:.1f}" width="{bar_w}" height="{bh1:.1f}" rx="4" fill="{col}"/>\n')
        svg.add(f'  <text x="{cx1:.1f}" y="{ax_y + ax_h - bh1 - 10:.1f}" class="sans" font-size="14" font-weight="700" fill="{INK}" text-anchor="middle">{c["hot_spot_range_mpa"]:.1f} MPa</text>\n')
        svg.add(f'  <text x="{cx1:.1f}" y="{ax_y + ax_h + 22}" class="sans" font-size="13.5" font-weight="700" fill="{INK}" text-anchor="middle">{escape(c["label"])}</text>\n')
        svg.add(f'  <text x="{cx1:.1f}" y="{ax_y + ax_h + 40}" class="sans" font-size="12" fill="{SLATE}" text-anchor="middle">{c["elements"]:,} C3D20R</text>\n')

        # Right bar
        cx2 = 686 + xf * ax_w
        d_scaled = c["miner_damage"] * 1e4
        bh2 = (d_scaled / d_max) * ax_h
        svg.add(f'  <rect x="{cx2 - bar_w / 2:.1f}" y="{ax_y + ax_h - bh2:.1f}" width="{bar_w}" height="{bh2:.1f}" rx="4" fill="{col}"/>\n')
        svg.add(f'  <text x="{cx2:.1f}" y="{ax_y + ax_h - bh2 - 10:.1f}" class="sans" font-size="14" font-weight="700" fill="{INK}" text-anchor="middle">{c["miner_damage"]:.3e}</text>\n')
        svg.add(f'  <text x="{cx2:.1f}" y="{ax_y + ax_h + 22}" class="sans" font-size="13.5" font-weight="700" fill="{INK}" text-anchor="middle">{escape(c["label"])}</text>\n')
        svg.add(f'  <text x="{cx2:.1f}" y="{ax_y + ax_h + 40}" class="sans" font-size="12" fill="{SLATE}" text-anchor="middle">{c["rainflow_cycles"]:g} cycles</text>\n')

    svg.provenance([
        "Source: docs/visualization/source/refined_fea_assessment.json. Geometry variants (not a mesh-convergence study); synthetic proportional loading."
    ])
    svg.save("07-refined-fea-cases", alias="refined-fea-case-results")


def plot_08_method_comparison(results: dict) -> None:
    comp = results["comparison"]
    methods = results["methods"]
    svg = PlotSVG(
        1180,
        590,
        "Linear versus quadratic demonstration comparison",
        "Comparison of uncorrected and thickness-corrected hot-spot stress range and Miner damage for linear and quadratic IIW extrapolation.",
    )
    svg.header(
        "Demonstration method comparison (Linear IIW vs Quadratic IIW)",
        f"Δσ difference: +{comp['sigma_difference_mpa']:.2f} MPa (+{comp['sigma_relative_difference_percent']:.2f}%) · Damage difference: +{comp['damage_relative_difference_percent']:.2f}%",
    )

    ax_w, ax_h, ax_y = 436, 304, 158
    s_max = 240.0
    d_max = 5.0
    draw_grid_axes(svg, 110, ax_y, ax_w, ax_h, [], [(v / s_max, f"{v}") for v in [0, 50, 100, 150, 200]], "", "Hot-spot stress range (MPa)", "Uncorrected vs thickness-corrected range")
    draw_grid_axes(svg, 686, ax_y, ax_w, ax_h, [], [(v / d_max, f"{v:.1f}") for v in [0.0, 1.0, 2.0, 3.0, 4.0, 5.0]], "", "Miner damage (×10⁻⁵)", "Palmgren–Miner damage")

    # Legend cleanly above plots (no collision with panel title)
    svg.add(f'  <rect x="860" y="98" width="14" height="14" rx="2" fill="{MUTED}"/>\n')
    svg.add(f'  <text x="880" y="110" class="sans" font-size="13.5" font-weight="600" fill="{INK}">Uncorrected</text>\n')
    svg.add(f'  <rect x="984" y="98" width="14" height="14" rx="2" fill="{BLUE}"/>\n')
    svg.add(f'  <text x="1004" y="110" class="sans" font-size="13.5" font-weight="600" fill="{INK}">Corrected</text>\n')

    names = ["Linear IIW", "Quadratic IIW"]
    xs_pos = [0.30, 0.70]
    for m, name, col, xf in zip(methods, names, [BLUE, TEAL], xs_pos):
        cx1 = 110 + xf * ax_w
        u_val = m["hot_spot"]["range_uncorrected_mpa"]
        c_val = m["hot_spot"]["range_corrected_mpa"]
        bw = 54
        h_u = (u_val / s_max) * ax_h
        h_c = (c_val / s_max) * ax_h
        svg.add(f'  <rect x="{cx1 - bw - 4:.1f}" y="{ax_y + ax_h - h_u:.1f}" width="{bw}" height="{h_u:.1f}" rx="3" fill="{MUTED}"/>\n')
        svg.add(f'  <rect x="{cx1 + 4:.1f}" y="{ax_y + ax_h - h_c:.1f}" width="{bw}" height="{h_c:.1f}" rx="3" fill="{BLUE}"/>\n')
        svg.add(f'  <text x="{cx1 - bw / 2 - 4:.1f}" y="{ax_y + ax_h - h_u - 8:.1f}" class="sans" font-size="12.5" font-weight="700" fill="{SLATE}" text-anchor="middle">{u_val:.1f}</text>\n')
        svg.add(f'  <text x="{cx1 + bw / 2 + 4:.1f}" y="{ax_y + ax_h - h_c - 8:.1f}" class="sans" font-size="12.5" font-weight="700" fill="{INK}" text-anchor="middle">{c_val:.1f}</text>\n')
        svg.add(f'  <text x="{cx1:.1f}" y="{ax_y + ax_h + 24}" class="sans" font-size="13.5" font-weight="700" fill="{INK}" text-anchor="middle">{name}</text>\n')

        cx2 = 686 + xf * ax_w
        d_val = m["damage"]["total_damage"] * 1e5
        hd = (d_val / d_max) * ax_h
        svg.add(f'  <rect x="{cx2 - 52:.1f}" y="{ax_y + ax_h - hd:.1f}" width="104" height="{hd:.1f}" rx="4" fill="{col}"/>\n')
        svg.add(f'  <text x="{cx2:.1f}" y="{ax_y + ax_h - hd - 10:.1f}" class="sans" font-size="14" font-weight="700" fill="{INK}" text-anchor="middle">{d_val:.3f} × 10⁻⁵</text>\n')
        svg.add(f'  <text x="{cx2:.1f}" y="{ax_y + ax_h + 24}" class="sans" font-size="13.5" font-weight="700" fill="{INK}" text-anchor="middle">{name}</text>\n')

    svg.provenance([
        "Source: CLI AssessmentService comparison for examples/demo/assessment.json. Synthetic demonstration output; not design allowables."
    ])
    svg.save("08-method-comparison")


def plot_10_performance(rows: List[dict]) -> None:
    final = rows[-1]
    imp = 100.0 * (final["before_s"] - final["after_s"]) / final["before_s"]
    svg = PlotSVG(
        1180,
        590,
        "Recorded before and after pipeline performance",
        "Measured wall-clock time and throughput before and after documented C++ pipeline optimizations across 100 to 1,000,000 samples.",
    )
    svg.header(
        f"Pipeline throughput benchmark · 1M samples: {imp:.1f}% faster ({final['after_s']:.3f} s)",
        "Recorded single-run wall-clock time and throughput before vs after optimization",
    )

    ax_w, ax_h, ax_y = 436, 304, 158
    s_min, s_max = math.log10(100), math.log10(1_000_000)
    t_min, t_max = math.log10(0.005), math.log10(2.0)
    r_max = 1_600_000.0

    xticks = [((math.log10(v) - s_min) / (s_max - s_min), sup_exp(v)) for v in [100, 1000, 10000, 100000, 1000000]]
    yticks_t = [((math.log10(v) - t_min) / (t_max - t_min), f"{v:g}") for v in [0.01, 0.1, 1.0]]
    yticks_r = [(v / r_max, f"{v / 1e6:.1f}M" if v >= 1_000_000 else (f"{int(v/1000)}k" if v > 0 else "0")) for v in [0, 400_000, 800_000, 1_200_000, 1_600_000]]

    draw_grid_axes(svg, 110, ax_y, ax_w, ax_h, xticks, yticks_t, "Samples (log scale)", "Wall-clock time (s, log)", "Wall-clock time (lower is better)")
    draw_grid_axes(svg, 686, ax_y, ax_w, ax_h, xticks, yticks_r, "Samples (log scale)", "Throughput (samples / s)", "Throughput (higher is better)")

    # Legend cleanly above plots
    svg.add(f'  <line x1="920" y1="104" x2="950" y2="104" stroke="{MUTED}" stroke-width="2.6"/>\n')
    svg.add(f'  <circle cx="935" cy="104" r="4.5" fill="{MUTED}"/>\n')
    svg.add(f'  <text x="958" y="109" class="sans" font-size="13.5" font-weight="700" fill="{INK}">Before</text>\n')
    svg.add(f'  <line x1="1034" y1="104" x2="1064" y2="104" stroke="{TEAL}" stroke-width="2.8"/>\n')
    svg.add(f'  <rect x="1045" y="100" width="8" height="8" fill="{TEAL}"/>\n')
    svg.add(f'  <text x="1072" y="109" class="sans" font-size="13.5" font-weight="700" fill="{INK}">After</text>\n')

    for key_b, key_a, ax_x, y_fn, col_a in [
        ("before_s", "after_s", 110, lambda v: (math.log10(v) - t_min) / (t_max - t_min), BLUE),
        ("before_rate", "after_rate", 686, lambda v: v / r_max, TEAL),
    ]:
        pts_b = [(ax_x + ((math.log10(r["samples"]) - s_min) / (s_max - s_min)) * ax_w, ax_y + ax_h - y_fn(r[key_b]) * ax_h) for r in rows]
        pts_a = [(ax_x + ((math.log10(r["samples"]) - s_min) / (s_max - s_min)) * ax_w, ax_y + ax_h - y_fn(r[key_a]) * ax_h) for r in rows]
        svg.add(f'  <polyline points="{" ".join(f"{x:.1f},{y:.1f}" for x,y in pts_b)}" fill="none" stroke="{MUTED}" stroke-width="2.4" stroke-dasharray="5 4"/>\n')
        svg.add(f'  <polyline points="{" ".join(f"{x:.1f},{y:.1f}" for x,y in pts_a)}" fill="none" stroke="{col_a}" stroke-width="2.8"/>\n')
        for x, y in pts_b:
            svg.add(f'  <circle cx="{x:.1f}" cy="{y:.1f}" r="4.5" fill="{MUTED}" stroke="{WHITE}" stroke-width="1"/>\n')
        for x, y in pts_a:
            svg.add(f'  <rect x="{x - 4.5:.1f}" y="{y - 4.5:.1f}" width="9" height="9" fill="{col_a}" stroke="{WHITE}" stroke-width="1"/>\n')

    svg.provenance([
        "Source: docs/engineering/PERFORMANCE_RESULTS.md. Single measured run per sample size; software throughput only, not fatigue validation."
    ])
    svg.save("10-performance-comparison")


def plot_demo_rainflow_and_damage(results: dict) -> None:
    m = results["methods"][0]
    svg = PlotSVG(
        1180,
        590,
        "Demonstration rainflow and Miner damage summary",
        "Rainflow cycle counts and non-zero Miner damage contributions for the primary linear IIW synthetic demonstration.",
    )
    svg.header(
        "Synthetic demonstration: Rainflow cycles & Miner damage (Linear IIW)",
        f"48.5 total cycles · Corrected hot-spot range {m['hot_spot']['range_corrected_mpa']:.2f} MPa · Total Miner damage D = {m['damage']['total_damage']:.3e}",
    )
    bins = m["rainflow"]["bins"]
    r_min_log = math.log10(min(b["range_mpa"] for b in bins) * 0.8)
    r_max_log = math.log10(max(b["range_mpa"] for b in bins) * 1.15)
    c_max = max(b["cycles"] for b in bins) * 1.15

    ax_w, ax_h, ax_y = 436, 332, 134
    xticks1 = [((math.log10(v) - r_min_log) / (r_max_log - r_min_log), f"{v}") for v in [10, 20, 50, 100, 200] if r_min_log <= math.log10(v) <= r_max_log]
    yticks1 = [(v / c_max, f"{v}") for v in [0, 2, 4, 6, 8] if v <= c_max]
    draw_grid_axes(svg, 110, ax_y, ax_w, ax_h, xticks1, yticks1, "Stress range Δσ (MPa, log)", "Cycle count", "Rainflow histogram (thesis_four_point)")
    for b in bins:
        xx = 110 + ((math.log10(b["range_mpa"]) - r_min_log) / (r_max_log - r_min_log)) * ax_w
        yy = ax_y + ax_h - (b["cycles"] / c_max) * ax_h
        svg.add(f'  <line x1="{xx:.1f}" y1="{ax_y + ax_h}" x2="{xx:.1f}" y2="{yy:.1f}" stroke="{BLUE}" stroke-width="2" stroke-opacity="0.35"/>\n')
        svg.add(f'  <circle cx="{xx:.1f}" cy="{yy:.1f}" r="5.5" fill="{BLUE}" stroke="{WHITE}" stroke-width="1.2"/>\n')

    contrib = sorted([b for b in m["damage"]["per_bin"] if b.get("contribution", 0) > 0], key=lambda b: b["range_mpa"])
    v_min_log = math.floor(math.log10(min(b["contribution"] for b in contrib))) - 0.3
    v_max_log = math.ceil(math.log10(max(b["contribution"] for b in contrib))) + 0.3
    xticks2 = [((e - v_min_log) / (v_max_log - v_min_log), sup_exp(10.0 ** e)) for e in range(int(math.floor(v_min_log)), int(math.ceil(v_max_log)) + 1) if v_min_log <= e <= v_max_log]
    draw_grid_axes(svg, 690, ax_y, ax_w, ax_h, xticks2, [], "Damage contribution n / N (log)", "", "Non-zero Miner damage per bin")
    row_h = ax_h / max(len(contrib), 1)
    bar_h = min(20.0, row_h * 0.68)
    for i, b in enumerate(contrib):
        cy = ax_y + ax_h - (i + 0.5) * row_h
        bw = max(4.0, ((math.log10(b["contribution"]) - v_min_log) / (v_max_log - v_min_log)) * ax_w)
        svg.add(f'  <rect x="690" y="{cy - bar_h / 2:.1f}" width="{bw:.1f}" height="{bar_h:.1f}" rx="3" fill="{TEAL}"/>\n')
        svg.add(f'  <text x="682" y="{cy + 4:.1f}" class="sans" font-size="11.5" fill="{SLATE}" text-anchor="end">{b["range_mpa"]:.1f} MPa</text>\n')

    svg.provenance([
        "Source: CLI AssessmentService output for examples/demo/assessment.json. Deterministic synthetic demonstration; not experimental evidence."
    ])
    svg.save("demo-rainflow-and-damage")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cli", type=Path, default=ROOT / "build" / "release" / "bin" / "hsa-uq-cli.exe")
    args = parser.parse_args()

    data = load_history()
    cfg = json.loads(CONFIG.read_text(encoding="utf-8"))
    results = load_results(args.cli)
    refined = json.loads(REFINED_FEA_PATH.read_text(encoding="utf-8"))
    perf = load_performance()

    plot_01_reference_histories(data)
    plot_02_extrapolated_histories(data)
    plot_03_rainflow_bins(results)
    plot_04_miner_contributions(results)
    plot_05_sensitivity(results)
    plot_06_sn_curve(cfg)
    plot_07_refined_fea(refined["cases"])
    plot_08_method_comparison(results)
    plot_10_performance(perf)
    plot_demo_rainflow_and_damage(results)


if __name__ == "__main__":
    main()
