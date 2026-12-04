# HSA-UQ — User Guide

For civil and structural engineers. No C++, JSON or command-line knowledge is required for the desktop application.

## 1. Launch the application

```powershell
.\build\gui\bin\hsa-uq-desktop.exe
```

## 2. Create or open a project

From the Overview screen, choose **New Assessment** or open an existing HSA-UQ project. A demonstration project is available immediately (`Quick access to sample demonstrations`) so you can try the full workflow without external data.

## 3. Import a dataset

Choose **Import Dataset** and pick a CSV file through the file picker. Recommended layout:

```
time_s,sigma_0p4t_mpa,sigma_0p9t_mpa,sigma_1p0t_mpa,sigma_1p4t_mpa
```

Preview the imported data before proceeding. All values must have explicit units (MPa for stress, s for time).

## 4. Configure the assessment

On **Assessment Configuration**:
- Plate thickness (mm).
- Hot-spot type (IIW type "a" for welded plate joints).
- Extrapolation method: **Linear** or **Quadratic** IIW.
- S-N convention: **CA** (constant amplitude) or **VA** (variable amplitude).
- Thickness-correction parameters (reference thickness, exponent).
- Robustness parameters when needed.

The application maintains the JSON configuration internally — you do not need to edit JSON files manually.

## 5. Validate and run

Choose **Run Assessment**. The application validates the configuration and executes:
1. IIW extrapolation (applied to every time sample).
2. Thickness correction (only when plate thickness > reference thickness).
3. Rainflow cycle counting.
4. S-N evaluation (CA or VA).
5. Palmgren–Miner damage.

## 6. View results

The **Results** screen shows, in separate sections:
- Structural hot-spot stress (uncorrected and corrected).
- Extrapolation method and exact weights.
- Rainflow cycle counts (full cycles weight 1.0, half-cycles 0.5).
- CA/VA convention and S-N parameters.
- Thickness correction factor.
- Total Miner damage D and criticality status (D ≥ 1 flagged; D = 1 is a design index, not a universal failure threshold).
- Robustness results (if configured).
- Dataset provenance and verification status.

## 7. Generate a report

Choose **Generate report** to produce a standalone offline HTML scientific report with charts:
- Surface stress history at reference locations.
- Extrapolated hot-spot stress history.
- Linear vs quadratic comparison.
- Reversal-point visualization.
- Rainflow cycle histogram.
- S-N curve with CA and VA branches.
- Applied cycle ranges on the S-N curve.
- Individual Miner damage contributions.
- Reference-distance robustness plot.
- Mesh sensitivity plot (where applicable).

The report opens without an internet connection (Plotly.js is included locally). Use your browser's print function to save as PDF.

## 8. Demonstration mode

Open the sample demonstration from the Overview. It uses a clearly labelled **synthetic** stress history (not real FEA or experimental data) and walks through: import, validation, configuration, linear/quadratic extrapolation, rainflow cycles, S-N curve, damage, sensitivity, HTML dashboard and reproducibility information.

## 9. Understanding outputs

- **Hot-spot stress range:** effective stress range used for fatigue.
- **Miner damage D:** cumulative damage. D ≥ 1 is flagged critical (design index).
- **Criticality:** not a universal physical failure threshold.
- **Synthetic vs FEA vs experimental:** every figure is labelled by provenance. Synthetic demonstration data are never presented as FEA or experimental results.

## 10. Command-line (optional)

Advanced users can run assessments from the command line:

```powershell
.\build\core\bin\hsa-uq-cli.exe run examples/demo/assessment.json --out reports/demo
.\build\core\bin\hsa-uq-cli.exe verify        # analytical verification AV1-AV10
.\build\core\bin\hsa-uq-cli.exe info          # software and environment info
```
