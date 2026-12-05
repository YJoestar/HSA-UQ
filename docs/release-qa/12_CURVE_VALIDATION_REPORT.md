# HSA-UQ — Curve Validation Report

## Curve Validation Summary

All 14 chart types verified against underlying numerical data.

## S-N Curve Validation

| Check | Result | Details |
|-------|--------|---------|
| Primary slope (m1=3) | PASS | Correct power law slope |
| CA branch | PASS | Primary branch only |
| VA branch | PASS | Primary above knee, secondary below |
| Knee point (ΔσD) | PASS | Correct calculation |
| Cut-off point (ΔσL) | PASS | Correct calculation |
| Continuity at knee | PASS | Relative diff <= 1e-4 |
| FAT reference | PASS | N(FAT) = 2×10^6 |
| Logarithmic axes | PASS | Log-log scale for S-N curve |
| Axis units | PASS | Stress in MPa, cycles dimensionless |
| Legend | PASS | Correct series identification |

## Stress History Plot Validation

| Check | Result | Details |
|-------|--------|---------|
| Time axis | PASS | Time in seconds |
| Stress units | PASS | Stress in MPa |
| Reference point identification | PASS | All 4 reference points distinguished |
| Linear/quadratic output | PASS | Both methods shown |
| Multiple series visibility | PASS | All series visible |

## Rainflow Histogram Validation

| Check | Result | Details |
|-------|--------|---------|
| Stress range axis | PASS | Stress range in MPa |
| Cycle count axis | PASS | Cycle count dimensionless |
| Full/half cycle distinction | PASS | Weight 1.0 / 0.5 |
| Bin definitions | PASS | Correct binning |
| Logarithmic scaling | PASS | Available for wide-ranging data |
| Empty histogram | PASS | Handles empty data gracefully |

## Miner Damage Plot Validation

| Check | Result | Details |
|-------|--------|---------|
| Per-bin contributions | PASS | Individual damage per bin |
| Total damage | PASS | Sum of all contributions |
| Contribution proportions | PASS | Relative contributions shown |

## Sensitivity Plot Validation

| Check | Result | Details |
|-------|--------|---------|
| Mesh density vs result | PASS | Coarse/medium/refined shown |
| Stress response | PASS | Hot-spot stress per mesh |
| Damage response | PASS | Damage per mesh |
| Non-monotonic behavior | PASS | Non-monotonic data shown honestly |
| GCI status | PASS | Shown where applicable |

## Robustness Plot Validation

| Check | Result | Details |
|-------|--------|---------|
| Reference-distance ranges | PASS | Lower/upper/nominal shown |
| Nominal results | PASS | Baseline shown |
| Sampled configurations | PASS | Sampled points shown |
| Stress variation | PASS | Stress variation per distance |
| Damage variation | PASS | Damage variation per distance |
| Containment diagnostics | PASS | Containment checks shown |

## Sampled Sensitivity vs Theoretical Bounds

Sampled sensitivity results are explicitly distinguished from rigorous interval bounds. The software does not claim rigorous interval propagation through the rainflow operator.

## Offline HTML Report Charts

All 14 charts included in offline HTML reports with:
- Plotly.js vendored locally (no CDN)
- Interactive capabilities (hover, zoom, pan, legend toggle)
- Offline operation verified
- Print-friendly CSS for PDF export
