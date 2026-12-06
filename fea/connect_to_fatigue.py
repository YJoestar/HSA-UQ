#!/usr/bin/env python3
"""
HSA-UQ FEA-to-Fatigue Connection: Connect CalculiX FEA results to the
HSA-UQ AssessmentService.

Reads FEA results (fea_config.json + stress_history.csv) from a solved run,
generates a proportional load-history CSV (sigma(x,t) = lambda(t) * sigmaFEA(x))
and an HSA-UQ AssessmentConfiguration JSON file ready for AssessmentService.

Usage:
  python connect_to_fatigue.py <workdir> [--history demo|constant]
"""

import argparse
import json
import math
import os
import shutil
import sys
import hashlib
import subprocess
from datetime import datetime, timezone

# Default IIW FAT 90 S-N parameters (consistent with HSA-UQ codebase)
FATIGUE_CLASS_MPA = 90.0
M1 = 3.0
M2 = 5.0
N_KNEE = 1.0e7
N_CUT = 1.0e8
N_C = 2.0e6
T_REF_MM = 25.0
N_T = 0.2
PLATE_THICKNESS_MM = 10.0

# Proportional load history: variable-amplitude cycles
# lambda(t) is a normalized load factor (0 to 1+) applied to the FEA stress field
# This is a DEMONSTRATION history - not thesis-prescribed or measured


def generate_demo_load_history(n_steps=200):
    """
    Generate a deterministic variable-amplitude proportional load history.

    Returns: list of (time_s, load_factor) tuples
    """
    history = []
    t = 0.0
    dt = 0.05

    # Sequence of constant-amplitude blocks with varying amplitude
    blocks = [
        (1.0, 20),   # 20 cycles at lambda=1.0
        (0.5, 15),   # 15 cycles at lambda=0.5
        (0.8, 10),   # 10 cycles at lambda=0.8
        (0.3, 25),   # 25 cycles at lambda=0.3
        (0.6, 12),   # 12 cycles at lambda=0.6
        (1.2, 8),    # 8 cycles at lambda=1.2 (overload)
        (0.4, 18),   # 18 cycles at lambda=0.4
        (0.9, 6),    # 6 cycles at lambda=0.9
    ]

    for amplitude, n_cycles in blocks:
        for _ in range(n_cycles):
            # Full cycle: 0 -> +amp -> 0 -> -amp -> 0 (reversals)
            history.append((t, 0.0)); t += dt
            history.append((t, amplitude)); t += dt
            history.append((t, 0.0)); t += dt
            history.append((t, -amplitude)); t += dt
            history.append((t, 0.0)); t += dt

    return history


def generate_constant_load_history(n_steps=100):
    """Generate a constant-amplitude history at lambda=1.0."""
    history = []
    dt = 0.1
    for i in range(n_steps):
        t = i * dt
        lam = 1.0 if i % 2 == 0 else -1.0  # Fully reversed
        history.append((t, lam))
    return history


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(8192), b""):
            h.update(chunk)
    return h.hexdigest()


def git_revision():
    repo_root = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
    result = subprocess.run(
        ["git", "-C", repo_root, "rev-parse", "HEAD"],
        check=True,
        capture_output=True,
        text=True,
    )
    revision = result.stdout.strip()
    if not revision:
        raise RuntimeError("Could not determine the source Git revision")
    return revision


def find_assessment_cli(cli_path=None):
    if cli_path:
        candidate = os.path.abspath(cli_path)
        if not os.path.isfile(candidate):
            raise FileNotFoundError(f"HSA-UQ CLI not found: {candidate}")
        return candidate

    repo_root = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
    candidates = [
        os.path.join(repo_root, "build", "release", "bin", "hsa-uq-cli.exe"),
        os.path.join(repo_root, "build", "debug", "bin", "hsa-uq-cli.exe"),
        os.path.join(repo_root, "build", "bin", "hsa-uq-cli.exe"),
    ]
    for candidate in candidates:
        if os.path.isfile(candidate):
            return candidate
    on_path = shutil.which("hsa-uq-cli")
    if on_path:
        return on_path
    raise FileNotFoundError(
        "HSA-UQ CLI not found; build it or pass its path with --cli"
    )


def main(argv=None):
    parser = argparse.ArgumentParser(
        description="Generate a fatigue history from FEA stresses and run AssessmentService."
    )
    parser.add_argument("workdir", help="Solved FEA directory")
    parser.add_argument(
        "--history", choices=("demo", "constant"), default="demo",
        help="Proportional load-history pattern (default: demo)",
    )
    parser.add_argument(
        "--cli", help="Path to hsa-uq-cli (defaults to the repository build output)"
    )
    args = parser.parse_args(argv)
    workdir = os.path.abspath(args.workdir)
    history_type = args.history

    # Read FEA configuration
    config_path = os.path.join(workdir, "fea_config.json")
    csv_path = os.path.join(workdir, "stress_history.csv")

    if not os.path.exists(config_path):
        print(f"FEA config not found: {config_path}")
        sys.exit(1)
    if not os.path.exists(csv_path):
        print(f"FEA stress CSV not found: {csv_path}")
        sys.exit(1)

    with open(config_path) as f:
        fea_config = json.load(f)

    # Read FEA reference point stresses
    ref_points = fea_config.get("reference_points", {})
    if not ref_points:
        print("No reference points found in FEA config")
        sys.exit(1)

    print(f"FEA reference points: {len(ref_points)}")
    for key, r in sorted(ref_points.items()):
        print(f"  {key}: x={r['x_mm']:.1f}mm, sigma_n={r['sigma_n_MPa']:.2f}MPa")

    # Generate load history
    if history_type == "demo":
        load_history = generate_demo_load_history()
        history_desc = "Variable-amplitude proportional load history (demonstration)"
    else:
        load_history = generate_constant_load_history()
        history_desc = "Constant-amplitude proportional load history"

    print(f"\nLoad history: {history_desc} ({len(load_history)} steps)")

    # Generate HSA-UQ stress history CSV
    # Format: time_s, Sxx_at_r1, Sxx_at_r2, Sxx_at_r3, Sxx_at_r4
    sorted_keys = sorted(ref_points.keys())
    csv_headers = ["time_s"] + [f"Sxx_{k}" for k in sorted_keys]

    out_csv = os.path.join(workdir, "fatigue_stress_history.csv")
    with open(out_csv, "w") as f:
        f.write(",".join(csv_headers) + "\n")
        for t, lam in load_history:
            row = [f"{t:.6f}"]
            for k in sorted_keys:
                sigma_fea = ref_points[k]["sigma_n_MPa"]
                sigma_t = lam * sigma_fea
                row.append(f"{sigma_t:.6f}")
            f.write(",".join(row) + "\n")

    print(f"Fatigue stress history CSV: {out_csv}")

    # Generate HSA-UQ AssessmentConfiguration JSON (schema for parseConfigurationJson)
    config = {
        "schema_version": "1.0",
        "project": {
            "name": "HSA-UQ FEA Demo",
            "assessment_id": f"fea_{fea_config['geometry']['representation']}_{fea_config['mesh']['element_type'].lower()}",
        },
        "provenance": {
            "data_origin": "calculix_fea",
            "solver": fea_config["solver"],
            "solver_version": fea_config["solver_version"],
            "stress_recovery": fea_config["stress_recovery"]["method"],
            "git_sha": git_revision(),
            "source_description": "Welded plate FEA - CalculiX C3D20R - proportional load scaling",
            "created_utc": datetime.now(timezone.utc).isoformat(),
        },
        "geometry": {
            "plate_thickness_mm": PLATE_THICKNESS_MM,
            "hot_spot_type": "a",
            "joint_family": "welded_plate",
        },
        "material": {
            "youngs_modulus_GPa": fea_config["material"]["E_MPa"] / 1000.0,
            "poisson_ratio": fea_config["material"]["nu"],
            "description": "S355 steel (EA=210000 MPa, nu=0.3)",
        },
        "stress_history": {
            "file": os.path.basename(out_csv),
            "time_column": "time_s",
            "time_unit": "s",
            "stress_unit": "MPa",
            "representation": "sampled",
            "columns": {
                str(ref_points[k]["ratio"]): f"Sxx_{k}"
                for k in sorted_keys
            },
        },
        "extrapolation": {
            "method": "linear_iiw",
            "reference_distances_ratio": [0.4, 1.0],
            "rainflow_convention": "thesis_four_point",
        },
        "s_n": {
            "fatigue_class_mpa": FATIGUE_CLASS_MPA,
            "m1": M1,
            "m2": M2,
            "N_C": N_C,
            "N_knee": N_KNEE,
            "N_cut": N_CUT,
            "convention": "VA",
        },
        "thickness_correction": {
            "t_ref_mm": T_REF_MM,
            "n_t": N_T,
        },
        "robustness": {
            "enabled": False,
            "samples_per_axis": 3,
            "intervals": [],
            "notes": "Robustness disabled for FEA demonstration",
        },
    }

    out_config = os.path.join(workdir, "assessment_config.json")
    with open(out_config, "w") as f:
        json.dump(config, f, indent=2)

    print(f"Assessment configuration JSON: {out_config}")

    cli_path = find_assessment_cli(args.cli)
    assessment = subprocess.run(
        [cli_path, "run", out_config, "--no-report"],
        capture_output=True,
        text=True,
        cwd=os.path.abspath(os.path.join(os.path.dirname(__file__), "..")),
    )
    if assessment.stdout:
        print(assessment.stdout, end="")
    if assessment.stderr:
        print(assessment.stderr, file=sys.stderr, end="")
    if assessment.returncode != 0:
        raise SystemExit(
            f"AssessmentService failed with exit code {assessment.returncode}"
        )

    # Compute checksums
    csv_sha = sha256_file(out_csv)
    config_sha = sha256_file(out_config)
    print(f"\nCSV SHA-256: {csv_sha[:16]}...")
    print(f"Config SHA-256: {config_sha[:16]}...")

    # Summary
    print("\n=== FEA-to-Fatigue Connection Summary ===")
    print(f"Geometry: {fea_config['geometry']['representation']}")
    print(f"Mesh: {fea_config['mesh']['element_type']}")
    print(f"Reference points: {len(ref_points)}")
    print(f"Load history steps: {len(load_history)}")
    print(f"Hot spot stress range (linear IIW): ~{ref_points[sorted_keys[0]]['sigma_n_MPa'] * 2:.1f} MPa (fully reversed)")
    print("AssessmentService run: PASS")


if __name__ == "__main__":
    main()
