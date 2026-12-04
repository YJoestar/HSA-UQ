# HSA-UQ — Mathematical Implementation Guide

Exact mapping of thesis formulas (Chapter 5) to C++ functions and classes.

## 1. IIW linear extrapolation (§5.1)

**Formula:**
σ_HS = (5/3)·σ_0.4t − (2/3)·σ_1.0t

**Exact weights:** w_0.4t = 5/3, w_1.0t = −2/3 (sum = 1).

**C++ mapping:**
- `LinearExtrapolation::computeWeights({0.4, 1.0})` → `weights = {5.0/3.0, -2.0/3.0}`
- `LinearExtrapolation::extrapolate(weights, {σ0, σ1})` → dot product
- `include/hsa/extrapolation.hpp`, `src/domain/extrapolation.cpp`

**Test:** AV1 (linear field exact), AV3 (weights sum = 1 ± 1e-12).

## 2. IIW quadratic extrapolation (§5.2)

**Formula:**
σ_HS = (63/25)·σ_0.4t − (56/25)·σ_0.9t + (18/25)·σ_1.4t

**Exact weights:** 63/25, −56/25, 18/25 (sum = 1).

**C++ mapping:**
- `QuadraticExtrapolation::computeWeights({0.4, 0.9, 1.4})` → exact rationals
- `QuadraticExtrapolation::extrapolate(weights, stresses)` → dot product

**Test:** AV2 (quadratic field exact), AV4 (weights sum = 1 ± 1e-12).

## 3. Stress-history extrapolation (§5.3)

**Rule:** Extrapolation applied to every time sample; rainflow is NOT run per reference point and then extrapolated.

**C++ mapping:** `runPipeline(dataset, strategy, ratios, ...)` extrapolates the full history first, then thickness correction, then rainflow on the corrected history.

**Test:** `StressHistory.ExtrapolationIsAppliedBeforeRainflow`.

## 4. Rainflow counting (§5.4, Appendix A)

**Convention:** thesis four-point procedure, recorded as `RainflowConvention::ThesisFourPoint`. Not claimed equivalent to ASTM E1049 / Amzallag four-point without executed comparison.

**Documented behaviour:**
- Reversal extraction: turning points; consecutive duplicates (plateaus) compressed; first/last kept as boundaries.
- Four-point condition: window {xᵢ, xᵢ₊₁, xᵢ₊₂, xᵢ₊₃} extracts full cycle (xᵢ₊₁, xᵢ₊₂) iff range(xᵢ₊₁,xᵢ₊₂) ≤ range(xᵢ,xᵢ₊₁) AND ≤ range(xᵢ₊₂,xᵢ₊₃).
- Removal: both endpoints removed; scan restarts at same index.
- Full cycle weight 1.0; residual half-cycles weight 0.5.
- Stress range = |xᵢ₊₁ − xᵢ₊₂|; mean = (xᵢ₊₁ + xᵢ₊₂)/2.

**C++ mapping:** `RainflowCounter::countReversals(span)`, `countSamples`, `reversalsFromSamples`; `include/hsa/rainflow.hpp`, `src/domain/rainflow.cpp`.

**Test:** AV5 (Appendix A worked example), plus plateau/negative/large-range/NaN tests.

## 5. IIW S-N curve (§5.5)

**Defaults:** FAT = 90 MPa, m1 = 3, m2 = 5, NC = 2×10^6, Nknee = 10^7, Ncut = 10^8.

**Primary branch:** N(Δσ) = C1 · Δσ^(−m1), C1 = FAT^m1 · NC.

**Knee stress (Eq 5.20):** ΔσD = FAT · (NC / Nknee)^(1/m1), so N(ΔσD) = Nknee.

**Secondary branch (VA):** C2 = ΔσD^m2 · Nknee; N(Δσ) = C2 · Δσ^(−m2).

**Cut-off stress (Eq 5.22):** ΔσL = ΔσD · (Nknee / Ncut)^(1/m2), so N(ΔσL) = Ncut.

**CA convention:** primary branch above fatigue limit; plateau below; zero damage below limit.

**VA convention:** primary above knee; secondary between cut-off and knee; zero damage below cut-off.

**C++ mapping:** `SNCurve::c1()`, `c2()`, `kneeStressMpa()`, `cutOffStressMpa()`, `evaluate(stress_range)` → `SNLife` (contributes, cycles_to_failure, branch).

**Tests:** AV6 (N(FAT)=2e6), AV7 (knee continuity), AV8 (cut-off), plus branch/invariant tests.

## 6. Thickness correction (§5.6)

**Formula:** σ_HS,corr = σ_HS · (tref / t)^nt, applied only when t > tref.

**Defaults:** tref = 25 mm, nt = 0.2.

**C++ mapping:** `ThicknessCorrection::correctStress(stress, thickness)`; `factor(thickness)`; `appliesTo(thickness)`.

**Test:** AV10 (identity at t = tref), plus applies-above-reference and invalid-rejection tests.

## 7. Palmgren–Miner damage (§5.7)

**Formula:** D = Σ (n_i / N_i).

**C++ mapping:** `MinerDamageCalculator::compute(histogram, curve)` → `DamageResult` (total_damage, per_bin with contribution = n/N, critical flag D ≥ 1).

**Note:** D = 1 is a codified design index, not a universal physical failure threshold.

**Test:** AV9 (one-bin identity D = n/N), critical-at-unity, below-cut-off-contributes-nothing.

## 8. Robustness study (§5.8)

**Distinctions:**
1. Extrapolation interval robustness — exact corner bounds (linear in stress).
2. Sampled downstream damage sensitivity — full non-smooth pipeline; NOT a rigorous interval bound.
3. Physical uncertainty — not implemented.

**C++ mapping:** `RobustnessStudy::run(dataset, strategy, intervals, curve, thickness, ...)` → `RobustnessResult` (nominal, corners, samples, containment flags, warnings).

**Tests:** Robustness.RejectsInvalidIntervals, plus containment checks.

## Rounded vs exact coefficients

Exact computational coefficients are stored in `ExtrapolationWeights.weights` and `exact_rational`. Rounded IIW normative display values are stored separately in `normative_display` and are never used in computation.
