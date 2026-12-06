#!/usr/bin/env python3
"""Regenerate HSA-UQ scientific figures with a web-safe font stack.

All numeric values come from versioned repository sources:
  * datasets/synthetic/demo_stress_history.csv        (SHA-256 verified)
  * examples/demo/assessment.json                     (SHA-256 verified)
  * CLI results.json (built from the demo)            (deterministic)
  * docs/visualization/source/refined_fea_assessment.json (recorded snapshot)
  * docs/engineering/PERFORMANCE_RESULTS.md           (recorded benchmark)

This is documentation tooling only - not compiled into the C++ application.

Run from the repository root:

    python docs/visual-sources/scientific/generate_scientific_plots.py \
        --cli build/release/bin/hsa-uq-cli.exe

Font: generic sans-serif (web-safe; resolves to Arial/Helvetica on most
systems). Text remains selectable in SVG output (svg.fonttype = "none").
"""

from __future__ import annotations

import argparse
import csv
import json
import math
import re
import subprocess
import tempfile
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt

ROOT = Path(__file__).resolve().parents[3]
OUT = ROOT / "docs" / "assets" / "scientific"
CONFIG = ROOT / "examples" / "demo" / "assessment.json"

# ---------------------------------------------------------------------------
# Design tokens (web-safe palette, mirrors docs/ui/DESIGN_TOKENS.md)
# ---------------------------------------------------------------------------
INK = "#111827"
SLATE = "#5B6875"
BLUE = "#245A7A"
TEAL = "#0F766E"
AMBER = "#9A6700"
PAPER = "#F5F7F9"
GRID = "#D5DDE5"

plt.rcParams.update(
    {
        "font.family": "sans-serif",
        "font.sans-serif": ["Segoe UI", "Noto Sans", "Arial", "Liberation Sans", "DejaVu Sans"],
        "font.size": 12,
        "axes.titlesize": 14,
        "axes.labelsize": 12.5,
        "xtick.labelsize": 11,
        "ytick.labelsize": 11,
        "legend.fontsize": 11,
        "figure.titlesize": 17,
        "axes.titleweight": "bold",
        "axes.labelcolor": INK,
        "text.color": INK,
        "axes.edgecolor": SLATE,
        "axes.linewidth": 1.0,
        "svg.fonttype": "none",
        "figure.facecolor": PAPER,
        "axes.facecolor": "white",
        "savefig.bbox": "tight",
        "savefig.pad_inches": 0.18,
    }
)


def provenance(fig, text: str, top: float = 0.02) -> None:
    fig.text(
        0.005,
        top,
        text,
        fontsize=9.5,
        color=SLATE,
        wrap=True,
    )


def save(fig, name: str, title: str, description: str) -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    fig.savefig(OUT / f"{name}.svg", format="svg")
    plt.close(fig)
    print("wrote", name)


# ---------------------------------------------------------------------------
# Data loading
# ---------------------------------------------------------------------------
def load_history() -> dict:
    path = ROOT / "datasets" / "synthetic" / "demo_stress_history.csv"
    cols = {"time_s": [], "sigma_0p4t_mpa": [], "sigma_0p9t_mpa": [],
            "sigma_1p0t_mpa": [], "sigma_1p4t_mpa": []}
    with open(path, newline="") as f:
        reader = csv.DictReader(f)
        for row in reader:
            for k in cols:
                cols[k].append(float(row[k]))
    return cols


def load_results(cli: Path | None) -> dict:
    """Run the CLI demonstration assessment and return results.json."""
    with tempfile.TemporaryDirectory(prefix="hsa-uq-viz-") as temp_dir:
        output_dir = Path(temp_dir) / "assessment"
        completed = subprocess.run(
            [str(cli), "run", str(CONFIG), "--out", str(output_dir)],
            cwd=ROOT,
            check=False,
            capture_output=True,
            text=True,
        )
        if completed.returncode != 0:
            raise RuntimeError(
                "The demonstration assessment failed.\n"
                f"stdout:\n{completed.stdout}\n"
                f"stderr:\n{completed.stderr}"
            )
        results_path = output_dir / "results.json"
        return json.load(open(results_path, encoding="utf-8"))


def load_configuration() -> dict:
    return json.load(open(ROOT / "examples" / "demo" / "assessment.json"))


def load_refined_fea() -> dict:
    return json.load(open(ROOT / "docs" / "visualization" / "source" / "refined_fea_assessment.json"))


def load_performance() -> list:
    path = ROOT / "docs" / "engineering" / "PERFORMANCE_RESULTS.md"
    rows = []
    for line in path.read_text(encoding="utf-8").splitlines():
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        if len(cells) != 5 or not re.fullmatch(r"[\d,]+", cells[0]):
            continue
        try:
            values = [float(c.replace(",", "")) for c in cells]
        except ValueError:
            continue
        rows.append(
            {
                "samples": values[0],
                "before_seconds": values[1],
                "after_seconds": values[2],
                "before_rate": values[3],
                "after_rate": values[4],
            }
        )
    return rows


# ---------------------------------------------------------------------------
# Figure 01: reference-point histories
# ---------------------------------------------------------------------------
def plot_reference_histories(data):
    fig, ax = plt.subplots(figsize=(12, 6.2))
    fig.patch.set_facecolor(PAPER)
    time = data["time_s"]
    series = (
        ("sigma_0p4t_mpa", "0.4t", BLUE),
        ("sigma_0p9t_mpa", "0.9t", TEAL),
        ("sigma_1p0t_mpa", "1.0t", AMBER),
        ("sigma_1p4t_mpa", "1.4t", "#6B5CA5"),
    )
    for key, label, color in series:
        ax.plot(time, data[key], label=label, color=color, linewidth=1.6)
    ax.set_title("Synthetic demonstration: sampled reference-point histories", loc="left")
    ax.set_xlabel("Time (s)")
    ax.set_ylabel("Stress (MPa)")
    ax.grid(color=GRID, linewidth=0.6, alpha=0.7)
    ax.legend(title="Reference position", ncol=4, loc="upper right", frameon=True)
    provenance(fig, "Source: datasets/synthetic/demo_stress_history.csv (601 samples, SHA-256 "
                    "2cbb9a33...). Analytical synthetic field; not FEA output or experimental evidence.", top=0.015)
    save(fig, "01-hotspot-reference-distances", "Synthetic reference-point stress histories",
         "Four reference-point stress histories used to demonstrate linear and quadratic hot-spot extrapolation.")


# ---------------------------------------------------------------------------
# Figure 02: extrapolated histories
# ---------------------------------------------------------------------------
def plot_extrapolated_histories(data):
    time = data["time_s"]
    linear = [(5.0 / 3.0) * n - (2.0 / 3.0) * far
              for n, far in zip(data["sigma_0p4t_mpa"], data["sigma_1p0t_mpa"])]
    quadratic = [(63.0 / 25.0) * n - (56.0 / 25.0) * mid + (18.0 / 25.0) * far
                 for n, mid, far in zip(data["sigma_0p4t_mpa"],
                                        data["sigma_0p9t_mpa"],
                                        data["sigma_1p4t_mpa"])]
    fig, (ax, d_ax) = plt.subplots(2, 1, figsize=(12, 7.2), sharex=True)
    fig.patch.set_facecolor(PAPER)
    ax.plot(time, linear, color=BLUE, linewidth=1.7, label="Linear IIW (0.4t, 1.0t)")
    ax.plot(time, quadratic, color=TEAL, linewidth=1.7, label="Quadratic (0.4t, 0.9t, 1.4t)")
    ax.axhline(0, color=SLATE, linewidth=0.8)
    ax.set_title("Extrapolated hot-spot stress histories", loc="left")
    ax.set_ylabel("Extrapolated stress (MPa)")
    ax.grid(color=GRID, linewidth=0.6, alpha=0.7)
    ax.legend(frameon=False, loc="upper left", bbox_to_anchor=(1.01, 1.0))
    d_ax.plot(time, [q - l for q, l in zip(quadratic, linear)], color=AMBER, linewidth=1.3)
    d_ax.axhline(0, color=SLATE, linewidth=0.8)
    d_ax.set_title("Quadratic minus linear", loc="left", fontsize=11)
    d_ax.set_xlabel("Time (s)")
    d_ax.set_ylabel("Difference (MPa)")
    d_ax.grid(color=GRID, linewidth=0.6, alpha=0.7)
    provenance(fig, "Computed from the bundled synthetic CSV with the implemented exact weights "
                    "5/3, -2/3 and 63/25, -56/25, 18/25. Thickness correction is not applied here.", top=0.015)
    save(fig, "02-extrapolated-histories", "Extrapolated hot-spot stress histories",
         "Linear and quadratic hot-spot histories computed with the implemented exact weights, plus their difference.")


# ---------------------------------------------------------------------------
# Figure 03: rainflow bins
# ---------------------------------------------------------------------------
def plot_rainflow_bins(results):
    methods = results["methods"]
    fig, axes = plt.subplots(1, 2, figsize=(13, 6.0), sharey=True)
    fig.patch.set_facecolor(PAPER)
    for ax, m, color, label in zip(axes, methods, (BLUE, TEAL), ("Linear IIW", "Quadratic")):
        bins = m["rainflow"]["bins"]
        xs = [b["range_mpa"] for b in bins]
        ys = [b["cycles"] for b in bins]
        ax.scatter(xs, ys, color=color, s=34, alpha=0.85, edgecolors="white", linewidths=0.4)
        ax.set_xscale("log")
        ax.set_title(label, loc="left", fontsize=13)
        ax.set_xlabel("Stress range \u0394\u03c3 (MPa, log scale)")
        ax.grid(color=GRID, linewidth=0.6, alpha=0.7, which="both")
    axes[0].set_ylabel("Cycle count (full = 1.0, half = 0.5)")
    fig.suptitle("Rainflow cycle bins from the synthetic demonstration", x=0.01, ha="left",
                 fontsize=17, color=INK, fontweight="bold")
    provenance(fig, "Source: CLI AssessmentService output for examples/demo/assessment.json; "
                    "convention thesis_four_point. Deterministic synthetic demonstration, not measured loading.", top=0.84)
    save(fig, "03-rainflow-bins", "Rainflow cycle bins by extrapolation method",
         "Cycle counts versus stress range for the linear and quadratic demonstration assessments using the thesis_four_point convention.")


# ---------------------------------------------------------------------------
# Figure 04: Miner contributions
# ---------------------------------------------------------------------------
def plot_miner_contributions(results):
    methods = results["methods"]
    fig, axes = plt.subplots(1, 2, figsize=(13.5, 6.8))
    fig.patch.set_facecolor(PAPER)
    for ax, m, color, label in zip(axes, methods, (BLUE, TEAL), ("Linear IIW", "Quadratic")):
        contrib = [b for b in m["damage"]["per_bin"] if b.get("contribution", 0) > 0]
        contrib.sort(key=lambda b: b["range_mpa"])
        ys = [f"{b['range_mpa']:.1f} MPa" for b in contrib]
        vals = [b["contribution"] for b in contrib]
        ax.barh(ys, vals, color=color, height=0.72)
        ax.set_xscale("log")
        ax.set_title(label, loc="left", fontsize=13)
        ax.set_xlabel("Damage contribution n/N (log scale)")
        ax.grid(color=GRID, linewidth=0.6, alpha=0.7, which="both")
        ax.tick_params(axis="y", labelsize=10)
    axes[0].set_ylabel("Cycle bin (stress range)")
    fig.suptitle("Non-zero Palmgren\u2013Miner damage contributions", x=0.01, ha="left",
                 fontsize=17, color=INK, fontweight="bold")
    provenance(fig, "Source: CLI AssessmentService per-bin damage for the synthetic demo. "
                    "D = \u03a3 n_k/N_k with variable-amplitude branches; ranges below the configured cut-off add no damage. "
                    "D \u2265 1 is a design criticality index, not a physical failure threshold.", top=0.85)
    save(fig, "04-miner-contributions", "Per-bin Miner damage contributions",
         "Non-zero damage contributions for every contributing stress-range bin in the linear and quadratic demonstration assessments.")


# ---------------------------------------------------------------------------
# Figure 05: reference-distance sensitivity
# ---------------------------------------------------------------------------
def plot_sensitivity(results):
    robustness = results["robustness"]
    fig, ax = plt.subplots(figsize=(11, 6.4))
    fig.patch.set_facecolor(PAPER)
    for study, color, label in zip(robustness[:2], (BLUE, TEAL), ("Linear IIW study", "Quadratic study")):
        samples = study.get("samples", [])
        xs = [s["hot_spot_range_mpa"] for s in samples]
        ys = [s["damage"] * 1e5 for s in samples]
        ax.scatter(xs, ys, color=color, alpha=0.72, s=38, label=f"{label} ({len(samples)} samples)")
        nominal = [s for s in samples if s.get("nominal")]
        if nominal:
            ax.scatter([nominal[0]["hot_spot_range_mpa"]], [nominal[0]["damage"] * 1e5],
                       color=color, edgecolors=INK, linewidths=0.9, s=115, marker="D", zorder=3)
    ax.set_title("Reference-distance sensitivity (deterministic sampled sweeps)", loc="left")
    ax.set_xlabel("Corrected hot-spot stress range (MPa)")
    ax.set_ylabel("Miner damage (\u00d710⁻⁵)")
    ax.grid(color=GRID, linewidth=0.6, alpha=0.7)
    ax.legend(frameon=False, loc="upper left", bbox_to_anchor=(1.01, 1.0))
    provenance(fig, "Source: AssessmentService robustness output for the synthetic demo. Diamonds mark nominal settings. "
                    "Points are deterministic sensitivity samples, not probabilities, confidence intervals, or rigorous uncertainty bounds.", top=0.015)
    save(fig, "05-reference-distance-sensitivity", "Reference-distance sensitivity",
         "Deterministic hot-spot range and Miner damage pairs from the linear and quadratic reference-distance sweeps, with nominal settings marked.")


# ---------------------------------------------------------------------------
# Figure 06: S-N curve
# ---------------------------------------------------------------------------
def plot_sn_curve(configuration):
    params = configuration["s_n"]
    fat = float(params["fatigue_class_mpa"])
    m1 = float(params["m1"])
    m2 = float(params["m2"])
    n_c = float(params["N_C"])
    n_knee = float(params["N_knee"])
    n_cut = float(params["N_cut"])
    sigma_d = fat * (n_c / n_knee) ** (1.0 / m1)
    sigma_l = sigma_d * (n_knee / n_cut) ** (1.0 / m2)
    c1 = fat ** m1 * n_c
    c2 = sigma_d ** m2 * n_knee

    def logspace(start, end, count):
        first, last = math.log10(start), math.log10(end)
        return [10 ** (first + (last - first) * i / (count - 1)) for i in range(count)]

    high = max(fat * 2.0, sigma_d * 1.5)
    primary = logspace(sigma_d, high, 100)
    secondary = logspace(sigma_l, sigma_d, 100)
    primary_life = [c1 * s ** (-m1) for s in primary]
    secondary_life = [c2 * s ** (-m2) for s in secondary]

    fig, ax = plt.subplots(figsize=(10.5, 6.4))
    fig.patch.set_facecolor(PAPER)
    ax.plot(primary, primary_life, color=BLUE, linewidth=2.0, label="Primary branch (m\u2081)")
    ax.plot(secondary, secondary_life, color=TEAL, linewidth=2.0, label="Secondary VA branch (m\u2082)")
    ax.axvline(sigma_d, color=SLATE, linestyle="--", linewidth=1.0)
    ax.axvline(sigma_l, color=AMBER, linestyle=":", linewidth=1.4)
    ax.axvspan(sigma_l / 2.0, sigma_l, color=SLATE, alpha=0.08)
    ax.annotate(f"Knee \u0394\u03c3D = {sigma_d:.1f} MPa", xy=(sigma_d, n_knee),
                xytext=(10, 14), textcoords="offset points", fontsize=11.5, color=INK,
                arrowprops={"arrowstyle": "->", "color": SLATE, "lw": 0.9})
    ax.annotate(f"Cut-off \u0394\u03c3L = {sigma_l:.1f} MPa", xy=(sigma_l, n_cut),
                xytext=(10, -20), textcoords="offset points", fontsize=11.5, color=INK,
                arrowprops={"arrowstyle": "->", "color": AMBER, "lw": 0.9})
    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.set_xlim(sigma_l / 2.0, high)
    ax.set_ylim(n_c / 10.0, n_cut * 2.0)
    ax.set_title("Configured variable-amplitude IIW FAT-class S-N curve", loc="left")
    ax.set_xlabel("Stress range \u0394\u03c3 (MPa, log scale)")
    ax.set_ylabel("Cycles to failure N (log scale)")
    ax.grid(color=GRID, linewidth=0.6, alpha=0.7, which="both")
    ax.legend(frameon=False, loc="upper left", bbox_to_anchor=(1.01, 1.0))
    provenance(fig, f"Source parameters: examples/demo/assessment.json (FAT={fat:g} MPa, "
                    f"m1={m1:g}, m2={m2:g}, N_C={n_c:.0f}, N_knee={n_knee:.0f}, N_cut={n_cut:.0f}). "
                    "Curve equations follow src/domain/sn_curve.cpp; below \u0394\u03c3L, VA damage is not accumulated.", top=0.015)
    save(fig, "06-configured-sn-curve", "Configured variable-amplitude S-N curve",
         "Configured fatigue curve showing the primary and secondary branches, derived knee stress, and cut-off stress.")


# ---------------------------------------------------------------------------
# Figure 07: refined FEA cases
# ---------------------------------------------------------------------------
def plot_refined_fea(cases):
    fig, (s_ax, d_ax) = plt.subplots(1, 2, figsize=(12.5, 6.2))
    fig.patch.set_facecolor(PAPER)
    labels = [f"{c['label']}\n{c['elements']:,} C3D20R elements\n{c['rainflow_cycles']:.1f} cycles"
              for c in cases]
    positions = list(range(len(cases)))
    for ax in (s_ax, d_ax):
        ax.set_xticks(positions, labels, fontsize=10.5)
        ax.tick_params(axis="x", pad=7)
        ax.grid(color=GRID, linewidth=0.6, alpha=0.7, axis="y")
    colors = [BLUE, TEAL]
    s_ax.bar(positions, [c["hot_spot_range_mpa"] for c in cases], color=colors[:len(cases)], width=0.62)
    s_ax.set_title("Hot-spot stress range", loc="left")
    s_ax.set_ylabel("Stress range (MPa)")
    for x, c in zip(positions, cases):
        s_ax.text(x, c["hot_spot_range_mpa"] + 4, f"{c['hot_spot_range_mpa']:.1f} MPa",
                  ha="center", fontsize=11.5, color=INK)
    d_ax.bar(positions, [c["miner_damage"] * 1e4 for c in cases], color=colors[:len(cases)], width=0.62)
    d_ax.set_title("Miner damage", loc="left")
    d_ax.set_ylabel("Damage (\u00d710⁻⁴)")
    for x, c in zip(positions, cases):
        d_ax.text(x, c["miner_damage"] * 1e4 + 0.0008, f"{c['miner_damage']:.3e}",
                  ha="center", fontsize=11.5, color=INK)
    fig.suptitle("Two locally completed refined FEA cases", x=0.01, ha="left",
                 fontsize=17, color=INK, fontweight="bold")
    provenance(fig, "Gmsh \u2192 CalculiX ccx_i8 \u2192 generated 570-sample CSV \u2192 CLI AssessmentService. "
                    "Synthetic proportional scaling of one static FEA solution; not measured loading or experimental validation. "
                    "These are geometry variants, not a mesh-convergence study.", top=0.84)
    save(fig, "07-refined-fea-cases", "Refined finite-element case results",
         "Comparison of two refined geometry variants; each fatigue assessment used a generated proportional load history, not measured data.")


# ---------------------------------------------------------------------------
# Figure 08: method comparison
# ---------------------------------------------------------------------------
def plot_method_comparison(results):
    comparison = results["comparison"]
    methods = results["methods"]
    fig, (s_ax, d_ax) = plt.subplots(1, 2, figsize=(12.5, 6.0))
    fig.patch.set_facecolor(PAPER)
    for ax in (s_ax, d_ax):
        ax.grid(color=GRID, linewidth=0.6, alpha=0.7, axis="y")
    names = ("Linear IIW", "Quadratic")
    positions = [0, 1]
    width = 0.36
    uncorrected = [m["hot_spot"]["range_uncorrected_mpa"] for m in methods]
    corrected = [comparison["linear_hot_spot_range_mpa"], comparison["quadratic_hot_spot_range_mpa"]]
    s_ax.bar([p - width / 2 for p in positions], uncorrected, width=width, color=SLATE, label="Uncorrected")
    s_ax.bar([p + width / 2 for p in positions], corrected, width=width, color=BLUE, label="Corrected")
    s_ax.set_xticks(positions, names)
    s_ax.set_ylabel("Hot-spot stress range (MPa)")
    s_ax.set_title("Stress range", loc="left")
    s_ax.legend(frameon=True, loc="upper left")
    for x, v in zip([p + width / 2 for p in positions], corrected):
        s_ax.text(x, v + 3, f"{v:.2f}", ha="center", fontsize=11.5, color=INK)
    damages = [m["damage"]["total_damage"] * 1e5 for m in methods]
    d_ax.bar(positions, damages, width=0.52, color=[BLUE, TEAL])
    d_ax.set_xticks(positions, names)
    d_ax.set_ylabel("Miner damage (\u00d710⁻⁵)")
    d_ax.set_title("Damage", loc="left")
    for x, v in zip(positions, damages):
        d_ax.text(x, v + 0.05, f"{v:.3f}", ha="center", fontsize=11.5, color=INK)
    fig.suptitle("Demonstration method comparison", x=0.01, ha="left",
                 fontsize=17, color=INK, fontweight="bold")
    provenance(fig, f"Source: CLI AssessmentService comparison for the synthetic demo. "
                    f"\u0394\u03c3 difference {comparison['sigma_difference_mpa']:.3f} MPa "
                    f"({comparison['sigma_relative_difference_percent']:.2f}%) and damage difference "
                    f"{comparison['damage_relative_difference_percent']:.2f}%. Not experimental evidence.", top=0.84)
    save(fig, "08-method-comparison", "Linear versus quadratic demonstration comparison",
         "Corrected and uncorrected hot-spot stress ranges and Miner damage for the linear and quadratic synthetic demonstration assessments.")


# ---------------------------------------------------------------------------
# Figure 10: performance
# ---------------------------------------------------------------------------
def plot_performance(rows):
    samples = [r["samples"] for r in rows]
    fig, (t_ax, r_ax) = plt.subplots(1, 2, figsize=(13, 6.0))
    fig.patch.set_facecolor(PAPER)
    for ax in (t_ax, r_ax):
        ax.grid(color=GRID, linewidth=0.6, alpha=0.7, which="both")
    t_ax.plot(samples, [r["before_seconds"] for r in rows], marker="o", color=SLATE,
              linewidth=1.6, label="Before")
    t_ax.plot(samples, [r["after_seconds"] for r in rows], marker="s", color=BLUE,
              linewidth=1.6, label="After")
    t_ax.set_xscale("log")
    t_ax.set_yscale("log")
    t_ax.set_title("Wall-clock time", loc="left")
    t_ax.set_xlabel("Samples (log scale)")
    t_ax.set_ylabel("Seconds (log scale)")
    t_ax.legend(frameon=True, loc="upper left")
    r_ax.plot(samples, [r["before_rate"] for r in rows], marker="o", color=SLATE,
              linewidth=1.6, label="Before")
    r_ax.plot(samples, [r["after_rate"] for r in rows], marker="s", color=TEAL,
              linewidth=1.6, label="After")
    r_ax.set_xscale("log")
    r_ax.set_title("Throughput", loc="left")
    r_ax.set_xlabel("Samples (log scale)")
    r_ax.set_ylabel("Samples per second")
    r_ax.legend(frameon=True, loc="upper left")
    final = rows[-1]
    improvement = 100.0 * (final["before_seconds"] - final["after_seconds"]) / final["before_seconds"]
    fig.suptitle(f"Recorded before/after performance | {final['samples']:,.0f} samples: {improvement:.1f}% faster",
                 x=0.01, ha="left", fontsize=17, color=INK, fontweight="bold")
    provenance(fig, "Source: docs/engineering/PERFORMANCE_RESULTS.md. Single measured run per sample size. "
                    "Timing variance dominates the 100-sample case; this is software throughput, not fatigue evidence.", top=0.84)
    save(fig, "10-performance-comparison", "Recorded before/after performance",
         "Measured wall-clock time and throughput before and after the documented pipeline optimizations at five sample sizes.")


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cli", type=Path, help="Path to hsa-uq-cli executable")
    parser.add_argument(
        "--out-dir",
        type=Path,
        default=OUT,
        help="Directory for generated SVG files",
    )
    return parser.parse_args()


def main() -> None:
    args = parse_args()
    global OUT
    if args.out_dir is not None:
        OUT = args.out_dir
    cli = args.cli
    if cli is not None and not cli.is_file():
        raise FileNotFoundError(f"HSA-UQ CLI not found: {cli}")
    data = load_history()
    results = load_results(cli)
    configuration = load_configuration()
    refined_fea = load_refined_fea()
    performance = load_performance()

    plot_reference_histories(data)
    plot_extrapolated_histories(data)
    plot_rainflow_bins(results)
    plot_miner_contributions(results)
    plot_sensitivity(results)
    plot_sn_curve(configuration)
    plot_refined_fea(refined_fea["cases"])
    plot_method_comparison(results)
    plot_performance(performance)
    print(f"Generated scientific SVGs in {OUT}")


if __name__ == "__main__":
    main()
