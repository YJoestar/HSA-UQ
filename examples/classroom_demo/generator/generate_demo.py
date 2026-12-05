#!/usr/bin/env python3
"""Generate the synthetic demonstration stress history for HSA-UQ.

The field is deliberately a quadratic surface-stress distribution

    sigma(x/t, t) = H(t) + b(t) * (x/t) + c(t) * (x/t)^2

so that the IIW quadratic extrapolation recovers H(t) exactly at x/t = 0.
This is analytical/synthetic data. It is NOT a finite-element result and is
NOT experimental evidence.
"""

from __future__ import annotations

import csv
import math
from pathlib import Path

RATIOS = (0.4, 0.9, 1.0, 1.4)
COLUMNS = {
    0.4: "sigma_0p4t_mpa",
    0.9: "sigma_0p9t_mpa",
    1.0: "sigma_1p0t_mpa",
    1.4: "sigma_1p4t_mpa",
}


def hotspot(t: float) -> float:
    return (
        60.0 * math.sin(2.0 * math.pi * 0.40 * t)
        + 35.0 * math.sin(2.0 * math.pi * 0.90 * t + 0.70)
        + 15.0 * math.sin(2.0 * math.pi * 2.10 * t + 1.20)
    )


def gradient_b(t: float) -> float:
    return 30.0 * math.sin(2.0 * math.pi * 0.40 * t + 0.50)


def curvature_c(t: float) -> float:
    return 12.0 * math.cos(2.0 * math.pi * 0.90 * t)


def main() -> None:
    out = Path(__file__).with_name("demo_stress_history.csv")
    dt = 0.05
    count = 601
    with out.open("w", newline="", encoding="utf-8") as stream:
        writer = csv.writer(stream)
        writer.writerow(["time_s", *(COLUMNS[r] for r in RATIOS)])
        for i in range(count):
            t = i * dt
            h = hotspot(t)
            b = gradient_b(t)
            c = curvature_c(t)
            row = [f"{t:.6f}"]
            for r in RATIOS:
                sigma = h + b * r + c * r * r
                row.append(f"{sigma:.10f}")
            writer.writerow(row)
    print(f"wrote {out} ({count} samples)")


if __name__ == "__main__":
    main()
