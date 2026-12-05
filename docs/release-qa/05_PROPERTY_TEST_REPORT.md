# HSA-UQ — Property Test Report

## Extrapolation Properties (25,000 cases)

| Property | Status | Details |
|----------|--------|---------|
| Linear field reproduction | PASS | Exact recovery of intercept and slope |
| Linear weight sum | PASS | 5/3 + (−2/3) = 1 within 1e-12 |
| Quadratic field reproduction | PASS | Exact recovery of constant term |
| Quadratic weight sum | PASS | 63/25 + (−56/25) + 18/25 = 1 within 1e-11 |
| Non-nominal distance weights | PASS | Correct Lagrange weight recalculation |
| Invalid reference counts | PASS | Rejects < 2 points for linear, < 3 for quadratic |
| Negative reference distance | PASS | Rejects negative ratios |
| Duplicate reference distance | PASS | Rejects duplicate ratios |
| NaN stress rejection | PASS | Rejects non-finite stress values |
| Nominal exact weights | PASS | 5/3, −2/3 and 63/25, −56/25, 18/25 exact |

## Rainflow Properties (25,000 cases)

| Property | Status | Details |
|----------|--------|---------|
| Non-negative cycle counts | PASS | All bin counts >= 0 |
| Non-negative stress ranges | PASS | All bin ranges >= 0 |
| Finite cycle values | PASS | All ranges and means finite |
| Bin sum matches total | PASS | Sum of bins == total cycles |
| Full/half cycle weights | PASS | Weight 1.0 for full, 0.5 for half |
| Empty/constant histories | PASS | Zero cycles |
| Reversal extraction consistency | PASS | Samples == reversals counting |
| Inf/NaN rejection | PASS | Rejects non-finite values |

## S-N Properties (15,000 cases)

| Property | Status | Details |
|----------|--------|---------|
| FAT reference normalization | PASS | N(FAT) = N_C |
| Primary slope | PASS | Correct m1 slope |
| Secondary slope | PASS | Correct m2 slope |
| Knee continuity | PASS | Continuous at knee stress |
| Cut-off behavior | PASS | Zero damage below cut-off |
| CA branch | PASS | Primary branch only |
| VA branch | PASS | Primary above knee, secondary below |
| Negative/zero range | PASS | No damage contribution |
| Monotonicity | PASS | Higher range = shorter life |
| Invalid parameters | PASS | Rejects invalid FAT, m1, m2, N_C, N_knee, N_cut |

## Thickness Correction Properties (15,000 cases)

| Property | Status | Details |
|----------|--------|---------|
| Identity at t = tref | PASS | Factor = 1.0 |
| Identity below tref | PASS | Factor = 1.0 |
| Correction above tref | PASS | Factor in (0,1], matches formula |
| Invalid thickness | PASS | Rejects invalid values |

## Miner Damage Properties (15,000 cases)

| Property | Status | Details |
|----------|--------|---------|
| One-bin identity | PASS | D = n/N |
| Additivity | PASS | Split/recombine preserves total |
| Multi-bin sum | PASS | Sum of individual damages |
| Zero cycles | PASS | Zero damage |
| Below cut-off | PASS | Zero damage contribution |
| Critical flag | PASS | D >= 1 flag correct |

## Robustness Properties (20,000 cases, in pipeline test)

| Property | Status | Details |
|----------|--------|---------|
| Nominal configuration | PASS | Runs successfully |
| Corner evaluations | PASS | Lower/upper distances |
| Weight recalculation | PASS | Weights recalculated per distance |
| Containment | PASS | Results within expected bounds |
| Determinism | PASS | Repeated runs identical |
