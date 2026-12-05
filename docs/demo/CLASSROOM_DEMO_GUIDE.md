# HSA-UQ Classroom Demonstration Guide

## Overview

The HSA-UQ classroom demonstration is a one-click, end-to-end workflow that
shows how the HSA-UQ computational engine assesses structural hot-spot stress
fatigue for welded plate joints. It is designed for professors and engineering
students to demonstrate the complete assessment workflow without requiring
external datasets, finite-element solvers, or manual configuration.

## How to Run the Demonstration

1. Launch `hsa-uq-desktop.exe` (double-click `Run-HSA-UQ.cmd`)
2. On the Overview screen, click **RUN DEMO** (or Assessment → Run Classroom Demo)
3. Wait for the four assessment scenarios to execute (each takes seconds)
4. The application automatically opens the Classroom Demo results workspace
5. Navigate through tabs: Overview → Stress Histories → Extrapolation → Rainflow → S-N Curves → Miner Damage → Thickness Correction → Robustness → Audit
6. Open the HTML report: `HSA-UQ_Classroom_Demonstration_Report.html`

## What the Demonstration Shows

### Scenario 1: Linear Extrapolation + VA Convention
- Extrapolates hot-spot stress using linear IIW weights (5/3, −2/3)
- Evaluates damage using variable-amplitude S-N convention
- Shows cycles below cut-off, between cut-off and knee, and above knee

### Scenario 2: Quadratic Extrapolation + VA Convention
- Extrapolates using quadratic IIW weights (63/25, −56/25, 18/25)
- Higher hot-spot stress than linear for the quadratic synthetic field
- VA convention captures secondary-branch damage

### Scenario 3: Linear Extrapolation + CA Convention
- Same hot-spot stress as Scenario 1 (same extrapolation method)
- CA convention only uses primary S-N branch
- Zero damage for ranges below the knee stress

### Scenario 4: Quadratic Extrapolation + CA Convention
- Same hot-spot stress as Scenario 2
- CA convention: zero damage for low-amplitude cycles below knee

## Key Comparisons Visible in the Demo

| Comparison | What It Shows |
|------------|---------------|
| Linear vs. Quadratic (same VA) | Extrapolation method changes hot-spot stress (40.5 vs 45.0 MPa) |
| CA vs. VA (same linear) | Convention changes damage (0 vs 1.8e-7) for same stress history |
| CA vs. VA (same quadratic) | Convention changes damage (0 vs 3.0e-7) for same stress history |
| Uncorrected vs. Corrected | Thickness correction scales all stresses by (25/30)^0.2 = 0.9642 |

## Data Origin

**SYNTHETIC ANALYTICAL DEMONSTRATION — NOT FEA OR EXPERIMENTAL DATA.**

All stress histories are generated from an analytical formula:
σ(x/t, t) = a(t) + b(t)·(x/t) + c(t)·(x/t)²

No finite-element model, no experimental measurement, no proprietary software
output is used or implied.

## Reports

The demonstration automatically generates:
- `HSA-UQ_Classroom_Demonstration_Report.html` — Offline HTML report with all charts
- `demo_manifest.json` — Complete machine-readable manifest with checksums
- `demo_validation.json` — Validation results against analytical expectations

## Requirements

- Windows 11
- HSA-UQ desktop application (Qt 6)
- No external solvers (CalculiX, Gmsh) required
- No internet connection required (Plotly.js is vendored locally)

## Known Limitations

- The demonstration uses a synthetic stress field, not measured data
- CalculiX FEA results are not included; external solver data is required for
  the mesh study tab
- The demonstration does not implement probabilistic uncertainty propagation
- Robustness results are sampled sensitivity, not rigorous interval bounds
