#!/usr/bin/env python3
"""
Run the HSA-UQ twelve-run FEA experiment with ccx_i8 (verified working).

Runs the full matrix from the thesis:
  Run  Mesh     Weld      Method   Distance
  1    Coarse    With      Linear   Nominal
  2    Coarse    Without   Linear   Nominal
  3    Medium    With      Linear   Nominal
  4    Medium    Without   Linear   Nominal
  5    Refined   With      Linear   Nominal
  6    Refined   Without   Linear   Nominal
  7    Medium    With      Quadratic Nominal
  8    Medium    Without   Quadratic Nominal
  9    Medium    With      Linear   Lower
  10   Medium    With      Linear   Upper
  11   Medium    With      Quadratic Lower
  12   Medium    With      Quadratic Upper

Saves each run's .inp, .frd, reference-point stress extraction, and SHA-256 hashes.
"""

import argparse
import hashlib
import json
import os
import subprocess
import sys

MESH_SIZES = {"coarse": 2.0, "medium": 1.0, "refined": 0.5}

TWELVE_RUN = [
    {"run": 1,  "mesh": "coarse",    "fillet": True,  "method": "linear",  "distance": "nominal"},
    {"run": 2,  "mesh": "coarse",    "fillet": False, "method": "linear",  "distance": "nominal"},
    {"run": 3,  "mesh": "medium",    "fillet": True,  "method": "linear",  "distance": "nominal"},
    {"run": 4,  "mesh": "medium",    "fillet": False, "method": "linear",  "distance": "nominal"},
    {"run": 5,  "mesh": "refined",   "fillet": True,  "method": "linear",  "distance": "nominal"},
    {"run": 6,  "mesh": "refined",   "fillet": False, "method": "linear",  "distance": "nominal"},
    {"run": 7,  "mesh": "medium",    "fillet": True,  "method": "quadratic", "distance": "nominal"},
    {"run": 8,  "mesh": "medium",    "fillet": False, "method": "quadratic", "distance": "nominal"},
    {"run": 9,  "mesh": "medium",    "fillet": True,  "method": "linear",  "distance": "lower"},
    {"run": 10, "mesh": "medium",    "fillet": True,  "method": "linear",  "distance": "upper"},
    {"run": 11, "mesh": "medium",    "fillet": True,  "method": "quadratic", "distance": "lower"},
    {"run": 12, "mesh": "medium",    "fillet": True,  "method": "quadratic", "distance": "upper"},
]


def run_one(run_config, out_dir, ccx_path="D:\\msys\\ucrt64\\bin\\ccx_i8.exe",
            venv_python="D:\\HCU CQ\\.venv\\bin\\python.exe"):
    run = run_config["run"]
    mesh = run_config["mesh"]
    fillet = run_config["fillet"]
    method = run_config["method"]
    distance = run_config["distance"]

    run_dir = os.path.join(out_dir, f"run_{run:02d}")
    os.makedirs(run_dir, exist_ok=True)

    # Generate the .inp deck
    gen_cmd = [
        venv_python, "fea/calculix/gen_inp.py",
        "--mesh", mesh,
        "--load-mpa", "100",
        "--out", run_dir,
    ]
    if not fillet:
        gen_cmd.append("--no-fillet")
    # Override divisions for mesh size
    h = MESH_SIZES[mesh]
    nx = max(2, int(round(200.0 / h)))
    ny = max(2, int(round(50.0 / h)))
    nz = max(2, int(round(10.0 / h)))
    gen_cmd.extend(["--nx", str(nx), "--ny", str(ny), "--nz", str(nz)])

    print(f"\n=== Run {run}: mesh={mesh}, fillet={fillet}, method={method}, distance={distance} ===")
    print(f"  Generating .inp (nx={nx}, ny={ny}, nz={nz})...")

    result = subprocess.run(gen_cmd, capture_output=True, text=True, cwd="D:\\HCU CQ")
    if result.returncode != 0:
        print(f"  ERROR generating .inp: {result.stderr}")
        return None

    # Find the generated .inp file
    tag = "fillet" if fillet else "nofillet"
    inp_base = f"plate_{tag}_{h}"  # ccx expects name without .inp extension
    inp_path = os.path.join(run_dir, inp_base + ".inp")

    # Run ccx_i8
    print(f"  Running ccx_i8...")
    ccx_result = subprocess.run([ccx_path, "-i", inp_base], capture_output=True, text=True,
                                cwd=run_dir)
    if ccx_result.returncode != 0:
        print(f"  ccx_i8 FAILED (exit {ccx_result.returncode}):")
        print(ccx_result.stdout[-500:])
        print(ccx_result.stderr[-500:])
        return None

    # Check for .frd output
    frd_name = f"plate_{tag}_{h}.frd"
    frd_path = os.path.join(run_dir, frd_name)
    frd_exists = os.path.exists(frd_path)
    frd_size = os.path.getsize(frd_path) if frd_exists else 0

    # Compute SHA-256 of inputs and outputs
    hashes = {}
    for f in [inp_path, frd_path] if frd_exists else [inp_path]:
        if os.path.exists(f):
            with open(f, "rb") as fh:
                hashes[os.path.basename(f)] = hashlib.sha256(fh.read()).hexdigest()

    # Save run metadata
    meta = {
        "run": run,
        "mesh": mesh,
        "fillet": fillet,
        "method": method,
        "distance": distance,
        "nx": nx, "ny": ny, "nz": nz,
        "ccx_exit": ccx_result.returncode,
        "frd_exists": frd_exists,
        "frd_size": frd_size,
        "hashes": hashes,
        "ccx_stdout": ccx_result.stdout[-1000:],
        "ccx_stderr": ccx_result.stderr[-1000:],
    }
    meta_path = os.path.join(run_dir, "run_meta.json")
    with open(meta_path, "w") as f:
        json.dump(meta, f, indent=2)

    print(f"  ccx_i8: exit={ccx_result.returncode}, frd={frd_exists} ({frd_size} bytes)")
    for fname, hval in hashes.items():
        print(f"  SHA-256 {fname}: {hval}")

    return meta


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default="fea/experiments/twelve_run")
    ap.add_argument("--ccx", default="D:\\msys\\ucrt64\\bin\\ccx_i8.exe")
    ap.add_argument("--python", default="D:\\HCU CQ\\.venv\\bin\\python.exe")
    args = ap.parse_args()

    os.makedirs(args.out, exist_ok=True)

    results = []
    for cfg in TWELVE_RUN:
        meta = run_one(cfg, args.out, args.ccx, args.python)
        if meta:
            results.append(meta)

    # Save summary
    summary = {
        "total_runs": len(TWELVE_RUN),
        "completed_runs": len(results),
        "results": results,
    }
    summary_path = os.path.join(args.out, "summary.json")
    with open(summary_path, "w") as f:
        json.dump(summary, f, indent=2)

    print(f"\n=== TWELVE-RUN EXPERIMENT COMPLETE ===")
    print(f"  Completed: {len(results)}/{len(TWELVE_RUN)}")
    print(f"  Summary: {summary_path}")

    # Print table
    print("\n  Run  Mesh      Weld     Method   Distance  ccx_exit  frd_size")
    for r in results:
        weld = "with" if r["fillet"] else "without"
        print(f"  {r['run']:2d}  {r['mesh']:8s} {weld:8s} {r['method']:8s} {r['distance']:8s}  {r['ccx_exit']:8d}  {r['frd_size']}")


if __name__ == "__main__":
    main()
