# HSA-UQ — Test Datasets

This folder contains CSV stress-history files for testing the HSA-UQ application. All are **synthetic demonstration data** — not FEA results and not experimental evidence.

## Verification datasets (analytical, expected values known)

| File | Reference columns | Expected result | Purpose |
|------|-------------------|-----------------|---------|
| `linear_field.csv` | 0.4t, 1.0t | Linear extrapolation = 50.0 MPa | AV1: verify linear extrapolation reproduces known linear field |
| `quadratic_field.csv` | 0.4t, 0.9t, 1.4t | Quadratic extrapolation ≈ 40.3 MPa | AV2: verify quadratic extrapolation reproduces known quadratic field |

## Edge-case datasets

| File | Description | Expected behavior |
|------|-------------|-------------------|
| `constant_stress.csv` | Constant 45 MPa at all ref points | Rainflow: no cycles (or single half-cycle); damage ≈ 0 |
| `monotonic_increasing.csv` | Strictly increasing stress | Rainflow: one half-cycle from min to max |
| `plateau_history.csv` | Alternating 40/60 MPa with plateaus | Rainflow: cycles counted, plateaus compressed |
| `negative_stress.csv` | Sinusoidal crossing zero | Rainflow: negative ranges handled, mean stresses vary |

## Invalid datasets (should be rejected with clear errors)

| File | Problem | Expected rejection |
|------|---------|-------------------|
| `invalid_nonmonotonic_timestamps.csv` | Timestamps go 0.0, 0.5, 0.3, 0.5, 1.0 (duplicate + non-monotonic) | `InputDataError`: non-monotonic / duplicate timestamps |
| `invalid_missing_columns.csv` | Missing 0.9t and 1.4t columns | `ConfigurationError`: missing mapped columns |
| `invalid_nonnumeric.csv` | Row 25 has `NOT_A_NUMBER` in 0.4t | `InputDataError`: non-numeric value |
| `invalid_nan_inf.csv` | Row 25 has `NaN`, row 30 has `Inf` | `InputDataError`: non-finite value |

## How to test in the desktop application

1. Launch `hsa-uq-desktop.exe` (double-click `Run-HSA-UQ.cmd`).
2. New Assessment → Import Dataset → pick a CSV from this folder.
3. Preview the data, then configure an assessment.
4. Assessment configs are in `examples/test/` — load the matching one:
   - `linear_field_assessment.json` → extrapolation: linear (0.4t, 1.0t)
   - `quadratic_field_assessment.json` → extrapolation: quadratic (0.4t, 0.9t, 1.4t)
   - Others use comparison mode (all four columns).
5. Validate → Run → View Results.
6. For invalid datasets, expect a clear error dialog explaining the rejection.

## How to test via CLI

```
# Valid assessment (linear field, AV1)
.\build\release\bin\hsa-uq-cli.exe run examples/test/linear_field_assessment.json --out reports/test_linear

# Valid assessment (quadratic field, AV2)
.\build\release\bin\hsa-uq-cli.exe run examples/test/quadratic_field_assessment.json --out reports/test_quadratic

# Invalid datasets - should all fail with clear errors:
.\build\release\bin\hsa-uq-cli.exe run examples/test/invalid_nonmonotonic_assessment.json --out reports/test_bad
.\build\release\bin\hsa-uq-cli.exe run examples/test/invalid_missing_columns_assessment.json --out reports/test_bad
.\build\release\bin\hsa-uq-cli.exe run examples/test/invalid_nonnumeric_assessment.json --out reports/test_bad
.\build\release\bin\hsa-uq-cli.exe run examples/test/invalid_nan_inf_assessment.json --out reports/test_bad
```

## Column layout reference

```
time_s,sigma_0p4t_mpa,sigma_0p9t_mpa,sigma_1p0t_mpa,sigma_1p4t_mpa
```

- `time_s`: time in seconds (must be strictly increasing, no duplicates)
- `sigma_0p4t_mpa`: stress at 0.4t, MPa
- `sigma_0p9t_mpa`: stress at 0.9t, MPa
- `sigma_1p0t_mpa`: stress at 1.0t, MPa
- `sigma_1p4t_mpa`: stress at 1.4t, MPa

Linear extrapolation requires columns 0.4t and 1.0t.
Quadratic extrapolation requires columns 0.4t, 0.9t, 1.4t.
Comparison mode requires all four.
