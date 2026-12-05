# HSA-UQ Classroom Demonstration — Dataset Methodology

## Stress Field Definition

The demonstration uses a deterministic analytical surface stress field defined
as:

```
σ(x/t, t) = a(t) + b(t)·(x/t) + c(t)·(x/t)²
```

where `x/t` is the normalized distance through the plate thickness, sampled at
the four IIW reference locations: 0.4, 0.9, 1.0, and 1.4.

## Time-Dependent Coefficients

The coefficient `a(t)` is a block program triangle wave:

| Block | Cycles | Amplitude (MPa) | Period (s) |
|-------|--------|-----------------|------------|
| 1 | 8 | ±45 | 2.4 |
| 2 | 10 | ±21 | 1.6 |
| 3 | 12 | ±12 | 1.2 |

The gradients are:
- b(t) = 0.15 · a(t) — linear gradient through thickness
- c(t) = 0.25 · a(t) — quadratic curvature through thickness

## Time Sampling

- Time step: dt = 0.05 s
- Total samples per block: cycles × period / dt
- Total samples: 993 (8 cycles × 48 + 10 cycles × 32 + 12 cycles × 24 + 1 closure point)

## Why This Stress History?

The block program was deliberately designed to produce rainflow cycles in three
regions of the IIW S-N curve:

1. **Below VA cut-off stress (~33.2 MPa):** The 12 MPa amplitude cycles produce
   stress ranges below the cut-off. These contribute zero damage in VA.

2. **Between cut-off and knee (~33.2 to 52.6 MPa):** The 21 MPa amplitude cycles
   produce stress ranges in the VA secondary branch region. These contribute
   damage using the secondary (shallower) S-N slope m2 = 5.

3. **Above knee stress (>52.6 MPa):** The 45 MPa amplitude cycles produce stress
   ranges above the knee. These contribute damage using the primary branch slope
   m1 = 3.

This allows the demonstration to show:
- How CA convention gives zero damage for all below-knee cycles
- How VA convention captures secondary-branch damage
- How linear vs quadratic extrapolation changes the hot-spot stress range

## Exact Rational Weights

The IIW extrapolation weights used:

**Linear (0.4t, 1.0t):**
- w₀.₄ = 5/3 = 1.6667
- w₁.₀ = −2/3 = −0.6667
- Sum: 1.0

**Quadratic (0.4t, 0.9t, 1.4t):**
- w₀.₄ = 63/25 = 2.52
- w₀.₉ = −56/25 = −2.24
- w₁.₄ = 18/25 = 0.72
- Sum: 1.0

For the quadratic synthetic field, the quadratic extrapolation reproduces the
weld-toe stress exactly. The linear extrapolation approximates it.

## Data Integrity

- SHA-256 checksums are recorded for the CSV dataset
- All values use explicit units (MPa for stress, s for time, mm for thickness)
- The stress-recovery convention is documented as "Analytical quadratic surface
  field sampled at x/t = 0.4, 0.9, 1.0, 1.4"
