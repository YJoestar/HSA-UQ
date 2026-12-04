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
- CLI (`run`, `validate`, `verify`, `info`) and Qt 6 desktop GUI.

## Executed but not independently verified

- The 52 unit tests are self-checks against the thesis formulas; they have not been cross-checked by an independent implementation.
- Performance benchmark (1M samples < 5 s) has not been measured.

## Pending (not executed)

- **CalculiX FEA integration:** No CalculiX or Gmsh executable detected in the environment. The twelve-run experimental matrix (mesh × weld × method × distance) has not been executed. Mesh study structures exist but all records are `DataOrigin::Synthetic` with `feaExecuted = false`; the report flags them as not executed. No solver results are fabricated.
- **Gmsh mesh generation:** Scripts not created.
- **py_fatigue independent comparison:** Not executed (optional research dependency).
- **Direct PDF export:** Not implemented; reports use browser print-to-PDF.
- **Cross-platform byte-identical determinism:** Not guaranteed (floating-point). Numerical equivalence criterion: same inputs on the same toolchain produce bit-identical outputs; across toolchains, results agree within a verified tolerance (to be quantified).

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
