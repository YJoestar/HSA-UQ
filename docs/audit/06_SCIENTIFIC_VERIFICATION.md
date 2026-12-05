# HSA-UQ — Scientific Verification (Phase 06)

## Methodology

All equations implemented in HSA-UQ were independently verified against the thesis (TheseHCQ.pdf, Chapter 5 and Appendices A/B). The analytical verification suite (AV1-AV10 plus additional cases X1-X2) is executed as part of both the CLI `verify` subcommand and the GoogleTest suite.

## Mandatory analytical verification (AV1-AV10)

| ID | Verification | Expected | Actual | Status |
|----|-------------|----------|--------|--------|
| AV1 | Linear extrapolation reproduces known linear field | 12.5 MPa | 12.5 MPa | PASS |
| AV2 | Quadratic extrapolation reproduces known quadratic field | -7.25 MPa | -7.25 MPa | PASS |
| AV3 | Linear weights sum to one (within 1e-12) | 1.0 | 1.0 | PASS |
| AV4 | Quadratic weights sum to one (within 1e-12) | 1.0 | 1.0 | PASS |
| AV5 | Rainflow reproduces Appendix A worked example | Full cycle r=7, mean=0.5, weight=1; half-cycles r=5,8,9,6 weight=0.5 | Full=yes, half=yes, total weight=3 | PASS |
| AV6 | N(FAT) = 2 × 10^6 within tolerance | 2,000,000 | 2,000,000 | PASS |
| AV7 | S-N continuity at the knee | relative difference <= 1e-6 | 8.00e-12 | PASS |
| AV8 | S-N cut-off behavior | N = 100,000,000 at cut-off stress | N = 100,000,000 | PASS |
| AV9 | One-bin Miner damage identity D = n/N | 6.8587e-06 | 6.8587e-06 | PASS |
| AV10 | Thickness correction identity at t = t_ref | 1.0 | 1.0 | PASS |

## Additional verification cases

| ID | Verification | Status |
|----|-------------|--------|
| X1 | Rainflow handles constant and empty histories (zero cycles) | PASS |
| X2 | Thickness correction applied only above t_ref (f(20)=1, f(40)=0.9103) | PASS |

## Equation-by-equation verification

### 5.1 IIW linear extrapolation

σHS = (5/3)σ0.4t − (2/3)σ1.0t

- Exact rational coefficients 5/3 and −2/3 used (not rounded display values)
- Weights sum to one, validated within 1e-12
- Linear-field reproduction verified (AV1)
- Boundary cases and non-finite stress values rejected
- Tested with: linear field, constant stress, negative stress, large stress values

### 5.2 IIW quadratic extrapolation

σHS = (63/25)σ0.4t − (56/25)σ0.9t + (18/25)σ1.4t

- Exact rational coefficients 63/25, −56/25, 18/25 used
- Weights sum to one, validated within 1e-12
- Quadratic-field reproduction verified (AV2)
- Non-nominal reference distances recompute Lagrange weights correctly
- Tested with: quadratic field, linear field reproduction, non-nominal distances

### 5.3 Stress-history extrapolation

- Extrapolation applied to every time sample BEFORE rainflow counting
- Not computed per-reference-point then histogram-extrapolated (correct per thesis §5.3)
- Verified by `StressHistory.ExtrapolationIsAppliedBeforeRainflow` test
- Non-finite stress values rejected; timestamps validated monotonic

### 5.4 Rainflow counting

Convention: `thesis_four_point` (documented, distinct from Amzallag)

- Reversal extraction with plateau compression (tolerance 1e-12)
- Four-point comparison: middle range ≤ first AND middle range ≤ last
- Full cycle weight 1.0; half cycle weight 0.5
- Residual half-cycles handled from remaining stack
- Reproduces Appendix A worked example (AV5)
- Empty/constant/monotonic/negative/large-value histories handled
- Non-finite input rejected

Note: The thesis describes the algorithm as ASTM E1049 four-point. py_fatigue distinguishes its ASTM E1049 implementation from its four-point Amzallag implementation. HSA-UQ implements the thesis's explicitly specified four-point procedure and documents it as `thesis_four_point`, not claiming equivalence to Amzallag or normative ASTM E1049 compliance.

### 5.5 S-N evaluation

- FAT = 90 MPa default; C1 = FAT^m1 × N_C
- Knee stress ΔσD = FAT × (N_C/N_knee)^(1/m1) per Equation 5.20
- C2 = ΔσD^m2 × N_knee
- Cut-off ΔσL = ΔσD × (N_knee/N_cut)^(1/m2) per Equation 5.22
- CA branch: primary only, plateau below fatigue limit, zero damage below limit
- VA branch: primary above knee, secondary between cut-off and knee, zero below cut-off
- Continuity at knee (AV7), cut-off behavior (AV8), N(FAT) tolerance (AV6) all verified

### 5.6 Thickness correction

σHS,corr = σHS × (tref/t)^nt, applied only when t > tref

- Defaults tref = 25 mm, nt = 0.2
- Identity at t = tref (AV10)
- Factor = 1.0 when t ≤ tref (no correction)
- Both corrected and uncorrected stresses recorded
- Tested with: t < ref, t = ref, t > ref, invalid thickness

### 5.7 Palmgren–Miner damage

D = Σ(ni/Ni)

- Full-cycle weight 1.0, half-cycle weight 0.5
- Per-bin contributions, total damage, criticality flag D ≥ 1
- Below-cutoff cycles counted but contribute zero damage
- D ≥ 1 described as codified design index, not universal physical threshold
- Tested with: one-bin identity (AV9), multiple bins, zero damage, criticality

### 5.8 Robustness and sensitivity

- Nominal + corner + sampled evaluations
- Weights recalculated whenever reference distances change
- Containment checks with documented distinction: NOT rigorous interval propagation
- Warning states sampled damage is deterministic sensitivity, not physical uncertainty

### 5.9 Unit safety

All values carry explicit units (MPa, GPa, mm, s, cycles). Configuration schema requires explicit units. No automatic unit conversions that could combine incompatible units.
