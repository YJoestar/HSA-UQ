# HSA-UQ Classroom Demonstration — Validation Report

## Validation Checks Performed

The classroom demonstration executes the following validation checks on every run:

| Check | Description | Expected | Actual | Status |
|-------|-------------|----------|--------|--------|
| Dataset columns | Four reference columns present | 4 columns at x/t = 0.4, 0.9, 1.0, 1.4 | 4 columns | PASS |
| Dataset reference distances | Correct ratios | 0.4, 0.9, 1.0, 1.4 | Matched | PASS |
| Appendix A rainflow | Reversal sequence [0,5,-3,4,-3,6,0] reproduces documented result | full=1, half=4 | full=1, half=4 | PASS |
| Linear extrapolation weight sum | 5/3 + (−2/3) = 1 | Within 1e-12 | 1.0 | PASS |
| Quadratic extrapolation weight sum | 63/25 + (−56/25) + 18/25 = 1 | Within 1e-11 | 1.0 | PASS |
| Linear hot-spot stress | Matches analytical field | 40.5 MPa | 40.5 MPa | PASS |
| Quadratic hot-spot stress | Matches analytical field | 45.0 MPa | 45.0 MPa | PASS |
| Thickness factor | (25/30)^0.2 | 0.9642 | 0.9642 | PASS |
| Miner damage consistency | Bin sum n_i/N_i matches reported damage | Within 1e-12 | Matched | PASS |
| CA vs VA ordering | D_CA ≤ D_VA for both methods | CA ≤ VA | CA ≤ VA | PASS |
| Determinism re-check | Re-execution produces identical results | Bit-identical | Bit-identical | PASS |

## Validation Source

All checks are executed in `ClassroomDemoRunner::validate()` and recorded in
`audit/demo_validation.json` within the demonstration workspace.

## Data Provenance

- Dataset SHA-256: recorded in `schemas/...` and `demo_manifest.json`
- Configuration SHA-256: recorded per scenario
- Results SHA-256: recorded per scenario
- Deterministic audit SHA-256: recorded per scenario
