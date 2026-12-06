#!/usr/bin/env python3
"""Regenerate provenance-labelled HSA-UQ scientific SVGs."""

from __future__ import annotations

import argparse
import csv
import hashlib
import json
import math
import subprocess
import sys
import tempfile
import textwrap
import xml.etree.ElementTree as ET
from pathlib import Path
from typing import Any

import matplotlib

matplotlib.use("Agg")

import matplotlib.pyplot as plt
from matplotlib.axes import Axes
from matplotlib.figure import Figure

DOCS_ROOT = Path(__file__).resolve().parents[2]
if str(DOCS_ROOT) not in sys.path:
    sys.path.insert(0, str(DOCS_ROOT))

from diagram_tooling.theme import (  # noqa: E402
    AMBER,
    BLUE,
    GRID,
    INK,
    PALETTE,
    PAPER,
    PLOT_FIGURE,
    SLATE,
    TEAL,
    TYPOGRAPHY,
)

PALE = PAPER


ROOT = Path(__file__).resolve().parents[3]
DATASET = ROOT / "datasets" / "synthetic" / "demo_stress_history.csv"
CONFIG = ROOT / "examples" / "demo" / "assessment.json"
REFINED_FEA_DATA = Path(__file__).with_name("refined_fea_assessment.json")
DEFAULT_OUTPUT = ROOT / "docs" / "assets" / "scientific"
EXPECTED_INPUT_SHA256 = {
    DATASET: "2cbb9a33ec8c5b81769cf38be265225ef6be22e89461c0f35edbf55c5998e285",
    CONFIG: "0c248acc3fdd52e97be41bdd356354622179427d0a2ca7f951dba30c7aea9cdc",
}

PALE = PAPER


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cli", type=Path, help="Path to hsa-uq-cli executable")
    parser.add_argument(
        "--out-dir",
        type=Path,
        default=DEFAULT_OUTPUT,
        help="Directory for generated SVG files",
    )
    parser.add_argument(
        "--preview-dir",
        type=Path,
        help="Optional directory for PNG previews used for visual review",
    )
    return parser.parse_args()


def locate_cli(requested: Path | None) -> Path:
    if requested is not None:
        candidate = requested if requested.is_absolute() else ROOT / requested
        if not candidate.is_file():
            raise FileNotFoundError(f"HSA-UQ CLI not found: {candidate}")
        return candidate

    names = ("hsa-uq-cli.exe", "hsa-uq-cli")
    candidates = [
        ROOT / "build" / "release" / "bin" / name for name in names
    ] + [ROOT / "build" / "core" / "bin" / name for name in names]
    for candidate in candidates:
        if candidate.is_file():
            return candidate
    raise FileNotFoundError(
        "HSA-UQ CLI was not found. Build the Release preset or pass --cli."
    )


def run_demo_assessment(cli: Path) -> dict[str, Any]:
    with tempfile.TemporaryDirectory(prefix="hsa-uq-visualization-") as temp_dir:
        output_dir = Path(temp_dir) / "assessment"
        completed = subprocess.run(
            [
                str(cli),
                "run",
                str(CONFIG),
                "--out",
                str(output_dir),
            ],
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
        if not results_path.is_file():
            raise FileNotFoundError(
                f"Assessment completed without results JSON: {results_path}"
            )
        with results_path.open(encoding="utf-8") as results_file:
            return json.load(results_file)


def load_history() -> dict[str, list[float]]:
    for path, expected_hash in EXPECTED_INPUT_SHA256.items():
        actual_hash = hashlib.sha256(path.read_bytes()).hexdigest()
        if actual_hash != expected_hash:
            raise ValueError(
                f"Input provenance changed for {path.relative_to(ROOT)}; "
                "review DATA_PROVENANCE.md and update the recorded SHA-256."
            )
    with DATASET.open(newline="", encoding="utf-8") as input_file:
        reader = csv.DictReader(input_file)
        required = (
            "time_s",
            "sigma_0p4t_mpa",
            "sigma_0p9t_mpa",
            "sigma_1p0t_mpa",
            "sigma_1p4t_mpa",
        )
        if reader.fieldnames is None or any(
            column not in reader.fieldnames for column in required
        ):
            raise ValueError(f"Unexpected synthetic history columns: {reader.fieldnames}")
        data = {column: [] for column in required}
        for row in reader:
            for column in required:
                data[column].append(float(row[column]))
    if not data["time_s"]:
        raise ValueError(f"Synthetic history is empty: {DATASET}")
    return data


def load_demo_configuration() -> dict[str, Any]:
    with CONFIG.open(encoding="utf-8") as config_file:
        return json.load(config_file)


def assessment_method(results: dict[str, Any], method_name: str) -> dict[str, Any]:
    methods = results.get("methods")
    if not isinstance(methods, list):
        raise ValueError("Assessment results do not contain a methods list")
    for method in methods:
        if method.get("method") == method_name:
            return method
    raise ValueError(f"Assessment results do not contain {method_name!r}")


def load_refined_fea_cases() -> list[dict[str, Any]]:
    with REFINED_FEA_DATA.open(encoding="utf-8") as data_file:
        data = json.load(data_file)
    if data["fatigue_history"]["measured_loading"]:
        raise ValueError("This plot source must remain labelled as synthetic loading")
    if not data["cases"]:
        raise ValueError("Refined FEA assessment data contains no cases")
    return data["cases"]


def add_provenance(fig: Figure, text: str, top: float = 0.93) -> None:
    layout = fig.get_layout_engine()
    if layout is not None:
        layout.set(rect=(0.025, 0.115, 0.98, top))
    from diagram_tooling.theme import wrap_words

    size = PLOT_FIGURE["provenance_size"]
    width_pt = fig.get_figwidth() * 72.0 * 0.955
    lines = wrap_words(text, size, width_pt, 1.0)
    line_fraction = size * 1.25 / (fig.get_figheight() * 72.0)
    for index, line in enumerate(lines):
        fig.text(
            0.012,
            0.012 + (len(lines) - 1 - index) * line_fraction,
            line,
            ha="left",
            va="bottom",
            fontsize=size,
            color=SLATE,
        )


def style_axes(ax: Axes) -> None:
    ax.set_facecolor("white")
    ax.grid(True, color=GRID, linewidth=0.7, alpha=0.85)
    ax.set_axisbelow(True)
    ax.tick_params(colors=INK, labelsize=PLOT_FIGURE["tick_size"])
    for spine in ax.spines.values():
        spine.set_color(GRID)


def finalize_figure(
    fig: Figure,
    name: str,
    title: str,
    description: str,
    output_dir: Path,
    preview_dir: Path | None,
) -> None:
    output_dir.mkdir(parents=True, exist_ok=True)
    svg_path = output_dir / f"{name}.svg"
    fig.savefig(
        svg_path,
        format="svg",
        bbox_inches="tight",
        facecolor=PALE,
        metadata={
            "Title": title,
            "Creator": "HSA-UQ scientific plot generator",
            "Date": None,
        },
    )
    add_svg_accessibility(svg_path, title, description)
    if preview_dir is not None:
        preview_dir.mkdir(parents=True, exist_ok=True)
        fig.savefig(
            preview_dir / f"{name}.png",
            format="png",
            dpi=150,
            bbox_inches="tight",
            facecolor=PALE,
        )
    plt.close(fig)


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
    normalized = "\n".join(
        line.rstrip() for line in path.read_text(encoding="utf-8").splitlines()
    )
    path.write_text(normalized + "\n", encoding="utf-8")


def plot_reference_history(
    data: dict[str, list[float]],
    output_dir: Path,
    preview_dir: Path | None,
) -> None:
    fig, ax = plt.subplots(figsize=(12, 6.4), constrained_layout=True)
    fig.set_facecolor(PALE)
    style_axes(ax)
    time = data["time_s"]
    for key, label, color in (
        ("sigma_0p4t_mpa", "0.4t", BLUE),
        ("sigma_0p9t_mpa", "0.9t", TEAL),
        ("sigma_1p0t_mpa", "1.0t", AMBER),
        ("sigma_1p4t_mpa", "1.4t", SLATE),
    ):
        ax.plot(time, data[key], label=label, color=color, linewidth=1.5)
    ax.set_title(
        "Synthetic demonstration: sampled reference-point histories",
        loc="left",
        pad=32,
    )
    ax.set_xlabel("Time (s)")
    ax.set_ylabel("Stress (MPa)")
    ax.legend(
        title="Reference position",
        frameon=False,
        ncol=4,
        loc="lower right",
        bbox_to_anchor=(1.0, 1.01),
        borderaxespad=0.0,
    )
    add_provenance(
        fig,
        "Source: datasets/synthetic/demo_stress_history.csv (601 samples). "
        "Analytical synthetic field; not FEA output or experimental evidence.",
    )
    finalize_figure(
        fig,
        "synthetic-reference-histories",
        "Synthetic reference-point histories",
        "Four reference-point stress histories from the bundled synthetic demonstration CSV.",
        output_dir,
        preview_dir,
    )


def plot_extrapolation(
    data: dict[str, list[float]],
    output_dir: Path,
    preview_dir: Path | None,
) -> None:
    time = data["time_s"]
    linear = [
        (5.0 / 3.0) * near - (2.0 / 3.0) * far
        for near, far in zip(data["sigma_0p4t_mpa"], data["sigma_1p0t_mpa"])
    ]
    quadratic = [
        (63.0 / 25.0) * near
        - (56.0 / 25.0) * middle
        + (18.0 / 25.0) * far
        for near, middle, far in zip(
            data["sigma_0p4t_mpa"],
            data["sigma_0p9t_mpa"],
            data["sigma_1p4t_mpa"],
        )
    ]
    fig, (ax, difference_ax) = plt.subplots(
        2, 1, figsize=(12, 7.4), sharex=True, constrained_layout=True
    )
    fig.set_facecolor(PALE)
    for axis in (ax, difference_ax):
        style_axes(axis)
    ax.plot(time, linear, color=BLUE, linewidth=1.7, label="Linear IIW")
    ax.plot(time, quadratic, color=TEAL, linewidth=1.7, label="Quadratic")
    ax.axhline(0.0, color=SLATE, linewidth=0.8)
    ax.set_title("Extrapolated hot-spot stress histories", loc="left", pad=30)
    ax.set_ylabel("Extrapolated stress (MPa)")
    ax.legend(
        frameon=False,
        ncol=2,
        loc="lower right",
        bbox_to_anchor=(1.0, 1.01),
        borderaxespad=0.0,
    )
    difference_ax.plot(
        time,
        [quad - lin for quad, lin in zip(quadratic, linear)],
        color=AMBER,
        linewidth=1.3,
    )
    difference_ax.axhline(0.0, color=SLATE, linewidth=0.8)
    difference_ax.set_title("Quadratic minus linear", loc="left", fontsize=PLOT_FIGURE["axes_title_size"])
    difference_ax.set_xlabel("Time (s)")
    difference_ax.set_ylabel("Difference (MPa)")
    add_provenance(
        fig,
        "Computed from the bundled synthetic CSV using weights 5/3, -2/3 and "
        "63/25, -56/25, 18/25. No thickness correction is applied in this plot.",
    )
    finalize_figure(
        fig,
        "extrapolated-hot-spot-histories",
        "Extrapolated hot-spot histories",
        "Linear and quadratic hot-spot stress histories computed from synthetic sampled reference-point stresses.",
        output_dir,
        preview_dir,
    )


def plot_assessment(
    results: dict[str, Any],
    output_dir: Path,
    preview_dir: Path | None,
) -> None:
    method = assessment_method(results, "linear_iiw")
    bins = method["rainflow"]["bins"]
    per_bin = method["damage"]["per_bin"]

    fig, (cycles_ax, damage_ax) = plt.subplots(
        1, 2, figsize=(13, 6.4)
    )
    fig.set_facecolor(PALE)
    fig.subplots_adjust(top=0.77, bottom=0.19, left=0.065, right=0.985, wspace=0.34)
    for ax in (cycles_ax, damage_ax):
        style_axes(ax)

    cycles_ax.scatter(
        [item["range_mpa"] for item in bins],
        [item["cycles"] for item in bins],
        color=BLUE,
        s=30,
        alpha=0.82,
        edgecolors="white",
        linewidths=0.4,
    )
    cycles_ax.set_xscale("log")
    cycles_ax.set_title("Rainflow bins", loc="left")
    cycles_ax.set_xlabel("Stress range (MPa, log scale)")
    cycles_ax.set_ylabel("Cycle count")

    contributing = [
        item for item in per_bin if item.get("contribution", 0.0) > 0.0
    ]
    contributing.sort(key=lambda item: item["range_mpa"])
    damage_ax.barh(
        [f"{item['range_mpa']:.1f} MPa" for item in contributing],
        [item["contribution"] for item in contributing],
        color=TEAL,
    )
    damage_ax.set_xscale("log")
    damage_ax.set_title("Non-zero Miner contributions", loc="left")
    damage_ax.set_xlabel("Damage contribution (log scale)")
    damage_ax.set_ylabel("Stress-range bin")

    hot_spot = method["hot_spot"]
    damage = method["damage"]
    fig.suptitle(
        "Synthetic demonstration fatigue assessment",
        x=0.01,
        ha="left",
        fontsize=17,
        color=INK,
        fontweight="bold",
    )
    fig.text(
        0.02,
        0.89,
        f"Hot-spot range  {hot_spot['range_corrected_mpa']:.3f} MPa",
        ha="left",
        va="center",
        fontsize=12,
        color=BLUE,
        fontweight="bold",
    )
    fig.text(
        0.39,
        0.89,
        f"Total cycles  {damage['total_cycles']:.1f}",
        ha="left",
        va="center",
        fontsize=12,
        color=TEAL,
        fontweight="bold",
    )
    fig.text(
        0.69,
        0.89,
        f"Miner damage  {damage['total_damage']:.3e}",
        ha="left",
        va="center",
        fontsize=12,
        color=AMBER,
        fontweight="bold",
    )
    add_provenance(
        fig,
        "Source: CLI AssessmentService output for examples/demo/assessment.json and "
        "datasets/synthetic/demo_stress_history.csv. thesis_four_point; synthetic only.",
    )
    finalize_figure(
        fig,
        "demo-rainflow-and-damage",
        "Demonstration rainflow bins and Miner contributions",
        "Rainflow cycle bins and non-zero Palmgren-Miner damage contributions from the bundled synthetic demonstration assessment.",
        output_dir,
        preview_dir,
    )


def plot_reference_sensitivity(
    results: dict[str, Any],
    output_dir: Path,
    preview_dir: Path | None,
) -> None:
    robustness = results.get("robustness")
    if not isinstance(robustness, list) or not robustness:
        raise ValueError("Assessment results do not contain a robustness study")
    samples = robustness[0].get("samples", [])
    if not samples:
        raise ValueError("Robustness results contain no samples")
    nominal = [sample for sample in samples if sample.get("nominal")]

    fig, ax = plt.subplots(figsize=(10.5, 6.4), constrained_layout=True)
    fig.set_facecolor(PALE)
    style_axes(ax)
    ax.scatter(
        [sample["hot_spot_range_mpa"] for sample in samples],
        [sample["damage"] * 1.0e5 for sample in samples],
        color=BLUE,
        alpha=0.7,
        s=36,
        label="Deterministic samples",
    )
    if nominal:
        ax.scatter(
            [nominal[0]["hot_spot_range_mpa"]],
            [nominal[0]["damage"] * 1.0e5],
            color=AMBER,
            edgecolors=INK,
            linewidths=0.8,
            s=95,
            marker="D",
            label="Nominal setting",
            zorder=3,
        )
    ax.set_title("Reference-distance sensitivity (sampled deterministic sweep)", loc="left")
    ax.set_xlabel("Corrected hot-spot stress range (MPa)")
    ax.set_ylabel("Miner damage (×10⁻⁵)")
    ax.legend(frameon=False, loc="upper left", bbox_to_anchor=(1.01, 1.0), borderaxespad=0.0)
    add_provenance(
        fig,
        "Source: AssessmentService robustness output for the synthetic demo. "
        "Points are deterministic samples, not probabilities, confidence intervals, "
        "or rigorous uncertainty bounds.",
    )
    finalize_figure(
        fig,
        "reference-distance-sensitivity",
        "Reference-distance sensitivity",
        "Sampled deterministic hot-spot range and Miner damage pairs for the bundled synthetic demonstration.",
        output_dir,
        preview_dir,
    )


def plot_sn_curve(
    configuration: dict[str, Any],
    output_dir: Path,
    preview_dir: Path | None,
) -> None:
    parameters = configuration["s_n"]
    fatigue_class = float(parameters["fatigue_class_mpa"])
    m1 = float(parameters["m1"])
    m2 = float(parameters["m2"])
    n_c = float(parameters["N_C"])
    n_knee = float(parameters["N_knee"])
    n_cut = float(parameters["N_cut"])
    sigma_d = fatigue_class * (n_c / n_knee) ** (1.0 / m1)
    sigma_l = sigma_d * (n_knee / n_cut) ** (1.0 / m2)
    c1 = fatigue_class**m1 * n_c
    c2 = sigma_d**m2 * n_knee

    def logspace(start: float, end: float, count: int) -> list[float]:
        first = math.log10(start)
        last = math.log10(end)
        return [10 ** (first + (last - first) * i / (count - 1)) for i in range(count)]

    high_stress = max(fatigue_class * 2.0, sigma_d * 1.5)
    primary_stress = logspace(sigma_d, high_stress, 80)
    secondary_stress = logspace(sigma_l, sigma_d, 80)
    primary_life = [c1 * stress ** (-m1) for stress in primary_stress]
    secondary_life = [c2 * stress ** (-m2) for stress in secondary_stress]

    fig, ax = plt.subplots(figsize=(10.5, 6.4), constrained_layout=True)
    fig.set_facecolor(PALE)
    style_axes(ax)
    ax.plot(primary_stress, primary_life, color=BLUE, linewidth=2.0, label="Primary branch")
    ax.plot(
        secondary_stress,
        secondary_life,
        color=TEAL,
        linewidth=2.0,
        label="Secondary VA branch",
    )
    ax.axvline(sigma_d, color=SLATE, linestyle="--", linewidth=1.0)
    ax.axvline(sigma_l, color=AMBER, linestyle=":", linewidth=1.4)
    ax.axvspan(sigma_l / 2.0, sigma_l, color=SLATE, alpha=0.08)
    ax.annotate(
        f"Knee ΔσD = {sigma_d:.1f} MPa",
        xy=(sigma_d, n_knee),
        xytext=(10, 15),
        textcoords="offset points",
        fontsize=11.5,
        color=INK,
        arrowprops={"arrowstyle": "->", "color": SLATE, "lw": 0.9},
    )
    ax.annotate(
        f"Cut-off ΔσL = {sigma_l:.1f} MPa",
        xy=(sigma_l, n_cut),
        xytext=(10, -22),
        textcoords="offset points",
        fontsize=11.5,
        color=INK,
        arrowprops={"arrowstyle": "->", "color": AMBER, "lw": 0.9},
    )
    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.set_xlim(sigma_l / 2.0, high_stress)
    ax.set_ylim(n_c / 10.0, n_cut * 2.0)
    ax.set_title("Configured variable-amplitude IIW FAT-class S-N curve", loc="left")
    ax.set_xlabel("Stress range Δσ (MPa, log scale)")
    ax.set_ylabel("Cycles to failure N (log scale)")
    ax.legend(frameon=False, loc="upper left", bbox_to_anchor=(1.01, 1.0), borderaxespad=0.0)
    add_provenance(
        fig,
        f"Source parameters: examples/demo/assessment.json (FAT={fatigue_class:g} MPa, "
        f"m1={m1:g}, m2={m2:g}, NC={n_c:.0f}, Nknee={n_knee:.0f}, Ncut={n_cut:.0f}). "
        "Curve equations follow src/domain/sn_curve.cpp. Below ΔσL, VA damage is not accumulated.",
    )
    finalize_figure(
        fig,
        "configured-variable-amplitude-sn-curve",
        "Configured variable-amplitude S-N curve",
        "Configured variable-amplitude fatigue curve showing the primary and secondary branches, knee stress, and cut-off stress.",
        output_dir,
        preview_dir,
    )


def plot_refined_fea_cases(
    cases: list[dict[str, Any]],
    output_dir: Path,
    preview_dir: Path | None,
) -> None:
    fig, (stress_ax, damage_ax) = plt.subplots(
        1, 2, figsize=(12.5, 6.4), constrained_layout=True
    )
    fig.set_facecolor(PALE)
    labels = [
        f"{case['label'].replace('Refined, ', '')}\n"
        f"{case['elements']:,} C3D20R elements\n"
        f"{case['rainflow_cycles']:.1f} cycles"
        for case in cases
    ]
    positions = list(range(len(cases)))

    for ax in (stress_ax, damage_ax):
        style_axes(ax)
        ax.set_xticks(positions, labels)
        ax.tick_params(axis="x", labelsize=10.5, pad=7)

    stress_ax.bar(
        positions,
        [case["hot_spot_range_mpa"] for case in cases],
        color=[BLUE, TEAL][: len(cases)],
        width=0.62,
    )
    stress_ax.set_title("Hot-spot stress range", loc="left")
    stress_ax.set_ylabel("Stress range (MPa)")
    for x, case in zip(positions, cases):
        stress_ax.text(
            x,
            case["hot_spot_range_mpa"] + 3.0,
            f"{case['hot_spot_range_mpa']:.1f} MPa",
            ha="center",
            fontsize=11.5,
            color=INK,
        )

    damage_ax.bar(
        positions,
        [case["miner_damage"] * 1.0e4 for case in cases],
        color=[BLUE, TEAL][: len(cases)],
        width=0.62,
    )
    damage_ax.set_title("Miner damage", loc="left")
    damage_ax.set_ylabel("Damage (×10⁻⁴)")
    for x, case in zip(positions, cases):
        damage_ax.text(
            x,
            case["miner_damage"] * 1.0e4 + 0.04,
            f"{case['miner_damage']:.3e}",
            ha="center",
            fontsize=11.5,
            color=INK,
        )

    fig.suptitle(
        "Two locally completed refined FEA cases",
        x=0.01,
        ha="left",
        fontsize=17,
        color=INK,
        fontweight="bold",
    )
    add_provenance(
        fig,
        "Gmsh → CalculiX ccx_i8 → generated 570-sample CSV → CLI AssessmentService. "
        "Synthetic proportional scaling of one static FEA solution; not measured loading "
        "or experimental validation. These are geometry variants, not a mesh-convergence study.",
        top=0.84,
    )
    finalize_figure(
        fig,
        "refined-fea-case-results",
        "Refined finite-element case results",
        "Comparison of two refined mesh geometry variants; each fatigue assessment used a generated proportional load history, not measured data.",
        output_dir,
        preview_dir,
    )


def main() -> None:
    args = parse_args()
    cli = locate_cli(args.cli)
    history = load_history()
    configuration = load_demo_configuration()
    results = run_demo_assessment(cli)
    refined_fea_cases = load_refined_fea_cases()
    plt.rcParams.update(
        {
            "font.family": "DejaVu Sans",
            "font.size": 12,
            "axes.titlesize": 13,
            "axes.labelsize": 12.5,
            "xtick.labelsize": 12,
            "ytick.labelsize": 12,
            "legend.fontsize": 12,
            "legend.title_fontsize": 12,
            "figure.titlesize": 17,
            "axes.titleweight": "bold",
            "axes.labelcolor": INK,
            "text.color": INK,
            "svg.fonttype": "none",
            "svg.hashsalt": "hsa-uq-scientific-plots",
        }
    )
    plot_reference_history(history, args.out_dir, args.preview_dir)
    plot_extrapolation(history, args.out_dir, args.preview_dir)
    plot_assessment(results, args.out_dir, args.preview_dir)
    plot_reference_sensitivity(results, args.out_dir, args.preview_dir)
    plot_sn_curve(configuration, args.out_dir, args.preview_dir)
    plot_refined_fea_cases(refined_fea_cases, args.out_dir, args.preview_dir)
    print(f"Generated six provenance-labelled SVGs in {args.out_dir}")


if __name__ == "__main__":
    main()
