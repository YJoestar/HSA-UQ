# HSA-UQ — Scientific and Numerical Correctness Audit

## Methodology

Each implemented equation was reviewed against the thesis (TheseHCQ(2).pdf) Chapter 5 and Appendices A/B. The computational sequence and all defaults were verified. All analytical verification cases AV1–AV10 pass.

## 6.1 Linear extrapolation — VERIFIED

Equation: σHS = (5/3)σ0.4t − (2/3)σ1.0t
- Exact rational coefficients 5/3 and −2/3 used (not rounded display values 1.67/−0.67) — `src/domain/extrapolation.cpp:96`
- Weights sum to one, validated within 1e-12 — `extrapolation.cpp:79-84`
- Reproduces a known linear field (test AV1) — passes
- Boundary cases and non-finite stress rejected — passes

## 6.2 Quadratic extrapolation — VERIFIED

Equation: σHS = (63/25)σ0.4t − (56/25)σ0.9t + (18/25)σ1.4t
- Exact rational coefficients 63/25, −56/25, 18/25 used — `extrapolation.cpp:101-102`
- Weights sum to one, validated within 1e-12 — passes
- Reproduces a known quadratic field (test AV2) — passes
- Non-nominal reference distances recompute Lagrange weights correctly — passes

## 6.3 Stress-history extrapolation — VERIFIED

- Extrapolation applied to every time sample BEFORE rainflow counting — `src/domain/pipeline.cpp:32-34` (per-sample weighted sum), `StressHistory.ExtrapolationIsAppliedBeforeRainflow` test passes
- Not computed per-reference-point then histogram-extrapolated (correct per thesis §5.3)
- Non-finite stress values rejected; timestamps validated monotonic

## 6.4 Rainflow counting — VERIFIED

Convention: `thesis_four_point` (documented, distinct from Amzallag)
- Reversal extraction with plateau compression (tolerance 1e-12) — `src/domain/stress_history.cpp:133-171`
- Four-point comparison: middle range ≤ first AND middle range ≤ last — `rainflow.cpp:127`
- Full cycle weight 1.0; half cycle weight 0.5 — `rainflow.cpp:129,143`
- Residual half-cycles handled from remaining stack — `rainflow.cpp:140-144`
- Reproduces Appendix A worked example — test passes
- Empty/constant/monotonic/negative/large-value histories handled — all pass
- Non-finite input rejected — passes

Note: The thesis describes the algorithm as ASTM E1049 four-point. py_fatigue distinguishes its ASTM E1049 implementation from its four-point Amzallag implementation. HSA-UQ implements the thesis's explicitly specified four-point procedure and documents it as `thesis_four_point`, not claiming equivalence to Amzallag or normative ASTM E1049 compliance.

## 6.5 S-N evaluation — VERIFIED

- FAT = 90 MPa default; C1 = FAT^m1 × N_C — `sn_curve.cpp:65`
- Knee stress ΔσD = FAT × (N_C/N_knee)^(1/m1) per Equation 5.20 — `sn_curve.cpp:66-67`
- C2 = ΔσD^m2 × N_knee — `sn_curve.cpp:68`
- Cut-off ΔσL = ΔσD × (N_knee/N_cut)^(1/m2) per Equation 5.22 — `sn_curve.cpp:69`
- CA branch: primary only, plateau below fatigue limit, zero damage below limit — passes
- VA branch: primary above knee, secondary between cut-off and knee, zero below cut-off — passes
- Continuity at knee (test AV7) — passes
- Cut-off behavior (test AV8) — passes
- N(FAT) = 2×10^6 within tolerance (test AV6) — passes

## 6.6 Thickness correction — VERIFIED

Equation: σHS,corr = σHS × (tref/t)^nt, applied only when t > tref
- Defaults tref = 25 mm, nt = 0.2 — `thickness.hpp:21-22`
- Identity at t = tref (test AV10) — passes
- Factor = 1.0 when t ≤ tref (no correction) — `thickness.cpp:26`
- Both corrected and uncorrected stresses recorded — `PipelineResult`

## 6.7 Palmgren–Miner damage — VERIFIED

Equation: D = Σ(ni/Ni)
- Full-cycle weight 1.0, half-cycle weight 0.5 — `damage.cpp:31`
- Per-bin contributions, total damage, criticality flag D ≥ 1 — `damage.hpp:22-29`
- Below-cutoff cycles counted but contribute zero damage — passes
- D ≥ 1 described as codified design index, not universal physical threshold — `assessment_service.cpp:177-179`

## 6.8 Robustness and sensitivity — VERIFIED

- Nominal + corner + sampled evaluations — `robustness.cpp`
- Weights recalculated whenever reference distances change — `pipeline.cpp` per combination
- Containment checks with documented distinction: NOT rigorous interval propagation — `robustness.cpp:204-220`
- Warning states sampled damage is deterministic sensitivity, not physical uncertainty

## 6.9 Unit safety

All values carry explicit units (MPa, GPa, mm, s, cycles). Configuration schema requires explicit units. No automatic unit conversions that could combine incompatible units.

## Scientific integrity

- No synthetic results presented as FEA or experimental evidence
- DataOrigin enum distinguishes Analytical/Synthetic/CalculixFea/IndependentBenchmark/Experimental
- FEA execution status is honest; synthetic demo data is labeled as such
