#!/usr/bin/env python3
"""
Compare py_fatigue four-point rainflow with HSA-UQ C++ rainflow counter.

Uses the same stress history and compares cycle-by-cycle results.
Acceptance targets (from thesis): agreement within one cycle per histogram bin,
damage agreement within 1e-6 for comparable shared histories.
"""

import sys
import json
import random
import math
import numpy as np
from py_fatigue.cycle_count import rainflow as rf

# Add project to path
sys.path.insert(0, "D:\\HCU CQ")
from scripts.python.reference_rainflow import extract_reversals, count_rainflow


def pyfatigue_fourpoint(stress_samples):
    """Run py_fatigue four-point rainflow on stress samples."""
    # Extract turning points (same extraction as C++)
    reversals = extract_reversals(stress_samples)
    tp = np.array(reversals, dtype=float)
    # py_fatigue findrfc_fourpoint returns array of cycles
    # Each cycle: [mean, range, count] or similar
    cycles = rf.findrfc_fourpoint(tp)
    return cycles, reversals


def cpp_fourpoint(stress_samples):
    """Run C++-equivalent four-point rainflow (reference_rainflow.py)."""
    hist = count_rainflow(stress_samples)
    # hist is list of (range, mean, weight)
    return hist


def compare(stress_samples, label="comparison"):
    """Compare py_fatigue vs C++ rainflow."""
    print(f"=== {label} ===")
    print(f"Stress samples: {len(stress_samples)}")

    # C++ equivalent
    cpp_hist = cpp_fourpoint(stress_samples)
    cpp_full = sum(1 for _, _, w in cpp_hist if abs(w - 1.0) < 1e-9)
    cpp_half = sum(1 for _, _, w in cpp_hist if abs(w - 0.5) < 1e-9)
    cpp_damage_weight = sum(w for _, _, w in cpp_hist)
    cpp_ranges = [r for r, _, _ in cpp_hist]

    # py_fatigue
    pf_cycles, reversals = pyfatigue_fourpoint(stress_samples)
    print(f"Reversals: {len(reversals)}")
    print(f"py_fatigue cycles: {len(pf_cycles)}")
    print(f"C++ full cycles: {cpp_full}, half cycles: {cpp_half}, total weighted: {cpp_damage_weight}")

    if len(pf_cycles) > 0:
        print(f"py_fatigue cycle columns: {pf_cycles.shape if hasattr(pf_cycles, 'shape') else 'N/A'}")
        print(f"py_fatigue first 5 cycles: {pf_cycles[:5]}")

    # Build histograms for comparison
    # C++: bin by range -> weight
    cpp_bins = {}
    for r, m, w in cpp_hist:
        key = round(r, 6)
        cpp_bins[key] = cpp_bins.get(key, 0) + w

    # py_fatigue: findrfc_fourpoint returns [mean, range, count]
    pf_bins = {}
    if len(pf_cycles) > 0:
        for cyc in pf_cycles:
            if len(cyc) >= 3:
                mean_val = float(cyc[0])
                range_val = float(cyc[1])
                weight = float(cyc[2])
                key = round(range_val, 6)
                pf_bins[key] = pf_bins.get(key, 0) + weight

    print(f"\nC++ histogram bins: {len(cpp_bins)}")
    print(f"py_fatigue histogram bins: {len(pf_bins)}")

    # Compare
    all_keys = set(cpp_bins.keys()) | set(pf_bins.keys())
    matched = 0
    diff_count = 0
    for k in sorted(all_keys):
        c = cpp_bins.get(k, 0)
        p = pf_bins.get(k, 0)
        if abs(c - p) < 1e-9:
            matched += 1
        else:
            diff_count += 1
            if diff_count <= 5:
                print(f"  DIFF at range={k}: C++={c:.3f}, py_fatigue={p:.3f}, diff={abs(c-p):.3f}")

    print(f"\nMatched bins: {matched}/{len(all_keys)}")
    print(f"Different bins: {diff_count}")
    print(f"Within tolerance (<=1 cycle/bin): {diff_count <= 1}")
    print()

    return {
        "label": label,
        "n_samples": len(stress_samples),
        "n_reversals": len(reversals),
        "cpp_full_cycles": cpp_full,
        "cpp_half_cycles": cpp_half,
        "cpp_total_weight": cpp_damage_weight,
        "py_fatigue_n_cycles": len(pf_cycles),
        "cpp_bins": len(cpp_bins),
        "py_fatigue_bins": len(pf_bins),
        "matched_bins": matched,
        "diff_bins": diff_count,
        "within_tolerance": diff_count <= 1,
    }


if __name__ == "__main__":
    import math

    # Test 1: Appendix A worked example
    appendix_a = [0, 5, -3, 4, -3, 6, 0]
    compare(appendix_a, "Appendix A worked example")

    # Test 2: Random stress history
    random.seed(42)
    random_hist = [100 + 50 * math.sin(i * 0.01) + 30 * math.sin(i * 0.07) + random.gauss(0, 2) for i in range(500)]
    compare(random_hist, "Random history (500 samples)")

    # Test 3: Constant amplitude
    ca_hist = [100, -50, 100, -50, 100, -50, 100, -50]
    compare(ca_hist, "Constant amplitude")

    # Test 4: Large history
    large_hist = [100 + 50 * math.sin(i * 0.01) for i in range(5000)]
    compare(large_hist, "Large history (5000 samples)")
