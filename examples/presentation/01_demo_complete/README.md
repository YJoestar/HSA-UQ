# Scenario 1 — Complete Workflow (Linear + Quadratic + VA + Robustness)

**Purpose:** Demonstrate the full HSA-UQ assessment pipeline end-to-end.

**Dataset:** `datasets/synthetic/demo_stress_history.csv` (synthetic, ~200 samples)

**What to do:**
1. Open HSA-UQ desktop.
2. New Assessment → Import Dataset → pick `demo_stress_history.csv`.
3. Load this config: `01_demo_complete/assessment.json`.
4. Configure: thickness 30 mm, hot-spot type "a", VA convention.
5. Select extrapolation: "comparison" (linear + quadratic).
6. Enable robustness with the shown intervals.
7. Validate → Run → View Results → Generate HTML report.

**What you'll see:**
- Both linear and quadratic IIW extrapolation results side-by-side.
- Rainflow cycle histogram (full cycles weight 1.0, half cycles 0.5).
- VA S-N curve with primary (above knee) and secondary (below knee) branches.
- Thickness correction applied (t=30 > tref=25, factor (25/30)^0.2).
- Palmgren–Miner total damage with per-bin contributions and criticality flag.
- Robustness study: nominal, corner, and sampled reference-distance evaluations.
- HTML dashboard with Plotly.js charts (offline).

**Key teaching point:** Synthetic data — explicitly labelled, not FEA or experimental evidence.
