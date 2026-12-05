# HSA-UQ — Presentation Examples

This folder contains ready-to-use example configurations for demonstrating HSA-UQ during a presentation. Each subfolder is a self-contained scenario with a README explaining what to click and what to expect.

## Scenario list

| # | Folder | Scenario | Dataset | Key feature demonstrated |
|---|--------|----------|---------|--------------------------|
| 1 | `01_demo_complete/` | Complete workflow | `demo_stress_history.csv` | Linear + quadratic, VA, robustness, HTML report |
| 2 | `02_linear_only/` | Linear extrapolation | `demo_stress_history.csv` | IIW linear: σHS = (5/3)σ0.4t − (2/3)σ1.0t |
| 3 | `03_quadratic_only/` | Quadratic extrapolation | `demo_stress_history.csv` | IIW quadratic: σHS = (63/25)σ0.4t − (56/25)σ0.9t + (18/25)σ1.4t |
| 4 | `04_ca_convention/` | CA convention | `demo_stress_history.csv` | Constant-amplitude fatigue-limit plateau |
| 5 | `05_invalid_config/` | Invalid config rejection | (none) | Input validation with clear error messages |
| 6 | `06_performance_1m/` | 1M-sample benchmark | `perf_1m_stress_history.csv` | Performance target (< 5 s for 1M samples) |

## How to run

1. Launch `hsa-uq-desktop.exe` (double-click `Run-HSA-UQ.cmd` or run `Build-And-Run-HSA-UQ.cmd`).
2. For each scenario: New Assessment → Import Dataset → pick the CSV → load the matching `assessment.json` → Configure → Validate → Run → View Results → Generate HTML report.
3. All reports open offline in any browser (Plotly.js vendored locally, no CDN).

## Important notes

- **All datasets are synthetic** — clearly labelled as such. They are not finite-element results and not experimental evidence.
- Scenario 5 (`05_invalid_config`) is intentionally broken — it demonstrates input validation, not a successful assessment.
- Scenario 6 uses a 54 MB CSV; import may take a few seconds.

## Locations

- Desktop executable: `build\release\bin\hsa-uq-desktop.exe`
- CLI executable: `build\release\bin\hsa-uq-cli.exe`
- One-click launcher: `Run-HSA-UQ.cmd`
- Build-and-run: `Build-And-Run-HSA-UQ.cmd`
