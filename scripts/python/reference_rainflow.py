#!/usr/bin/env python3
"""
Independent pure-Python reference rainflow counter (thesis four-point convention).

Purpose: cross-validate the C++ RainflowCounter (ThesisFourPoint) without depending
on py_fatigue (which could not be built: requires Rust/maturin, no wheel for Python 3.14).

Conventions documented here (matching HSA-UQ thesis Chapter 5 / Appendix A):
  * Reversal extraction: turning points; consecutive duplicates (plateaus) collapsed;
    first and last samples kept as history boundaries.
  * Four-point condition: window {x[i],x[i+1],x[i+2],x[i+3]} extracts full cycle
    (x[i+1],x[i+2]) iff range(x[i+1],x[i+2]) <= range(x[i],x[i+1]) AND
    <= range(x[i+2],x[i+3]).
  * Removal: both endpoints x[i+1], x[i+2] removed; scan restarts at same index.
  * Full cycle weight 1.0; residual half-cycles weight 0.5.
  * Stress range = |x[i+1]-x[i+2]|; mean = (x[i+1]+x[i+2])/2.

Output: list of (range_mpa, mean_mpa, weight) tuples.
"""

from __future__ import annotations

import math
import sys


def extract_reversals(samples):
    """Extract turning points; collapse plateaus; keep first/last boundaries."""
    if not samples:
        return []
    vals = [samples[0]]
    for v in samples[1:]:
        if abs(v - vals[-1]) > 1e-12:
            vals.append(v)
    if len(vals) == 1:
        return vals
    rev = [vals[0]]
    for i in range(1, len(vals) - 1):
        d0 = vals[i] - vals[i - 1]
        d1 = vals[i + 1] - vals[i]
        if (d0 > 1e-12 and d1 < -1e-12) or (d0 < -1e-12 and d1 > 1e-12):
            rev.append(vals[i])
    rev.append(vals[-1])
    return rev


def count_rainflow(reversals):
    """Four-point rainflow counting. Returns list of (range, mean, weight)."""
    x = list(reversals)
    hist = []
    i = 0
    while i + 3 < len(x):
        rm = abs(x[i + 1] - x[i + 2])
        rl = abs(x[i] - x[i + 1])
        rr = abs(x[i + 2] - x[i + 3])
        if rm <= rl and rm <= rr:
            hist.append((rm, (x[i + 1] + x[i + 2]) / 2.0, 1.0))
            del x[i + 1 : i + 3]
        else:
            i += 1
    for k in range(len(x) - 1):
        hist.append((abs(x[k] - x[k + 1]), (x[k] + x[k + 1]) / 2.0, 0.5))
    return hist


def count_samples(samples):
    rev = extract_reversals(samples)
    return count_rainflow(rev)


def main(argv):
    if len(argv) < 2:
        print("usage: reference_rainflow.py <stress values...>")
        return 2
    samples = [float(a) for a in argv[1:]]
    hist = count_samples(samples)
    print(f"samples={len(samples)} reversals={len(extract_reversals(samples))} cycles={len(hist)}")
    for r, m, w in hist:
        print(f"  range={r:.6f} mean={m:.6f} weight={w}")
    total_weighted = sum(c * w for _, _, w in hist for c in [1.0])
    print(f"total_weighted_cycles={total_weighted:.6f}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
