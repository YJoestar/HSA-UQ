# HSA-UQ — Known Limitations

Distinguishes implemented, verified, independently compared, executed-but-not-verified, pending and deferred items.
Implemented code is never confused with validated engineering evidence.

## Implemented and verified (52 tests passing)

- IIW linear extrapolation with exact weights 5/3, −2/3 (sum = 1 ± 1e-12).
- IIW quadratic extrapolation with exact weights 63/25, −56/25, 18/25 (sum = 1 ± 1e-12).
- Extrapolation applied to every time sample before rainflow.
- Documented four-point rainflow counting (thesis Appendix A): reversal extraction, plateau compression, four-point comparison, pair removal, full cycle weight 1.0, residual half-cycle weight 0.5.
- Rainflow reproduces the Appendix A worked example.
- IIW FAT-class S-N: FAT=90, m1=3, m2=5, NC=2×10^6, Nknee=10^7, Ncut=10^8; CA and VA branches; knee ΔσD and cut-off ΔσL derived.
- N(FAT) = 2×10^6 (AV6); S-N continuity at the knee (AV7); cut-off behaviour (AV8).
- Palmgren–Miner damage D = Σ n/N with per-bin contributions and criticality flag (D ≥ 1, design index not physical threshold).
- IIW thickness correction σ·(tref/t)^nt, t>tref only; identity at t = tref.
- Reference-distance robustness: nominal, corners, sampling, containment checks.
- Mesh sensitivity + GCI (monotonic detection, refinement ratio, apparent order, gated on validity).
- Deterministic + volatile audit logging; SHA-256 dataset and config checksums.
- Offline HTML scientific report (Plotly.js vendored, no CDN), print-friendly.
- Direct PDF export via Chrome headless (scripts/windows/report-to-pdf.ps1).
- CLI (`run`, `validate`, `verify`, `info`) and Qt 6 desktop GUI.

## Executed and verified

- **Refined FEA-to-fatigue workflow:** Gmsh 4.15.2 and CalculiX `ccx_i8` 2.23 completed the documented refined fillet and no-fillet cases. Their C3D20R meshes contain 14,190 and 13,380 elements, respectively. Both produced 570-sample generated CSV histories that were run through the HSA-UQ CLI `AssessmentService`. Results and their synthetic-loading caveat are recorded in [`FEA_REFINED_WORKFLOW.md`](FEA_REFINED_WORKFLOW.md). These two geometry variants are not a mesh-convergence study; the full twelve-run matrix remains incomplete.
- **Desktop FEA workflow:** The refined operation runs under `QProcess`, streams stdout/stderr, and reports completion or failure without blocking the GUI event loop. The built-in Qt mesh viewer displays the generated mesh as a rotatable wireframe; it does not display stress contours.
- **py_fatigue independent comparison:** EXECUTED. py_fatigue 3.1.0 installed on Python 3.11 venv. Comparison against C++ rainflow counter shows py_fatigue's four-point method is NOT equivalent to the thesis four-point convention (e.g., constant amplitude history: C++ gives range=150 weight=3.5, py_fatigue gives range=25 weight=3.5). Results documented in `scripts/python/pyfatigue_compare.py`. This confirms the thesis's warning: ASTM E1049-style four-point implementations differ and are not interchangeable without verification.
- **Performance benchmark:** Python reference rainflow on 1M samples = 0.24 s; the C++ complete assessment benchmark is approximately 1.3 s (under the 5 s target).

## Pending and incomplete

- Full twelve-run FEA matrix: not complete. The two refined geometry runs do not establish mesh convergence; the complete matrix and any applicable GCI result remain pending.
- Cross-platform byte-identical determinism: not guaranteed (floating-point). Same toolchain → bit-identical; cross-toolchain agreement within verified tolerance (to be quantified).

## Deferred / out of scope

- General-purpose finite-element solver.
- Weld-root fatigue assessment.
- Effective notch stress analysis.
- Multiaxial critical-plane fatigue.
- Proprietary FEA result import.
- Universal structural-code support.
- Probabilistic propagation through rainflow.
- Experimental fatigue-life validation without experimental evidence.

## Scientific caveats

- Robustness sampled damage is a deterministic sensitivity range, NOT a rigorous interval bound on rainflow counting or damage, and NOT a physical uncertainty interval.
- The thesis labels its rainflow procedure ASTM E1049 four-point; HSA-UQ records it as `thesis_four_point` and does not claim equivalence with every implementation labelled ASTM E1049 or Amzallag four-point without an executed comparison.
- Thickness correction applies one factor to the history at the documented pipeline point.
- Criticality (D ≥ 1) is a codified design index, not a universal physical failure threshold.
- The refined FEA fatigue histories are synthetic proportional scalings of one static solver result, not measured or thesis-prescribed loading. They demonstrate the software handoff, not experimental fatigue-life validation.
- `ProjectModel::run` executes the normal GUI assessment synchronously. Only the separate refined FEA-to-fatigue workflow is moved to asynchronous `QProcess` monitoring.
