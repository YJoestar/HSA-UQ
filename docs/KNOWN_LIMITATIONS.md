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

- **CalculiX FEA integration:** CalculiX 2.23 (`ccx_i8.exe`) and Gmsh 4.15.2 ARE available. The Windows `ccx.exe` (PaStiX) crashes on generated C3D20 decks, but `ccx_i8.exe` (64-bit integer) runs successfully. Twelve-run experimental matrix PARTIALLY EXECUTED: runs 01-02 (coarse mesh, with/without fillet, linear, nominal distance) completed successfully with valid .frd output (12.6 MB each) under `fea/experiments/twelve_run/run_01/` and `run_02/`. Medium-mesh runs (03-04, 07-12) and refined runs (05-06) are pending due to solver time (medium mesh = 100k elements, ~5+ min each). Deck generator (`fea/calculix/gen_inp.py`) and mesh scripts (`fea/geometry/`) are ready. Mesh study records use `DataOrigin::CalculixFea` for executed runs, `DataOrigin::Synthetic` for pending. No solver results fabricated.
- **py_fatigue independent comparison:** EXECUTED. py_fatigue 3.1.0 installed on Python 3.11 venv. Comparison against C++ rainflow counter shows py_fatigue's four-point method is NOT equivalent to the thesis four-point convention (e.g., constant amplitude history: C++ gives range=150 weight=3.5, py_fatigue gives range=25 weight=3.5). Results documented in `scripts/python/pyfatigue_compare.py`. This confirms the thesis's warning: ASTM E1049-style four-point implementations differ and are not interchangeable without verification.
- **Performance benchmark:** Python reference rainflow on 1M samples = 0.24 s (under 5 s target). C++ engine benchmark pending measurement.

## Pending (not executed)

- CalculiX refined-mesh runs (05-06): mesh structures and deck generator ready, pending solver time (refined mesh ~50k elements takes longer).
- Direct C++ engine performance benchmark (1M samples < 5 s): not yet measured via CLI.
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
