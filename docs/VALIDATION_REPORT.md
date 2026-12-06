# HSA-UQ — Validation Report

Summary of analytical verification (AV1–AV10) results and validation status.

## Test suite

- Framework: GoogleTest (52 tests, 12 suites).
- Result: **52 passed, 0 failed.**
- Log: `test_run_full.log`.
- Command: `ctest --test-dir build/<config> --output-on-failure` or run `build/<config>/bin/hsa-uq-tests.exe`.

## Analytical verification results

| ID | Requirement | Result |
|----|-------------|--------|
| AV1 | Linear extrapolation reproduces a known linear field | PASSED |
| AV2 | Quadratic extrapolation reproduces a known quadratic field | PASSED |
| AV3 | Linear weights sum to 1 within 1e-12 | PASSED |
| AV4 | Quadratic weights sum to 1 within 1e-12 | PASSED |
| AV5 | Rainflow reproduces the Appendix A worked example (full cycle weight 1.0, half-cycles 0.5) | PASSED |
| AV6 | N(FAT) = 2×10^6 within tolerance | PASSED |
| AV7 | S-N continuity at the knee | PASSED |
| AV8 | Correct S-N cut-off behaviour | PASSED |
| AV9 | One-bin Miner damage D = n/N | PASSED |
| AV10 | Thickness correction identity at t = tref | PASSED |

## Additional edge-case tests

- Empty histories, constant stress (plateau compression), monotonic histories, repeated reversal values, plateaus, negative stresses, very large values, NaN/infinity rejection, duplicate/non-monotonic timestamps, missing CSV columns, invalid configuration, invalid JSON, unsupported joint types, invalid reference distances, invalid S-N parameters, robustness containment, report generation, deterministic audit logging.

## FEA-to-fatigue execution

Two locally refined geometry variants (with and without a weld fillet) were
meshed with Gmsh 4.15.2, solved with CalculiX `ccx_i8` 2.23, post-processed
into 570-sample CSV histories, and assessed through the HSA-UQ CLI
`AssessmentService`. See [the recorded workflow and results](FEA_REFINED_WORKFLOW.md).
These cases verify the software handoff; the proportional load histories are
synthetic, the two geometries are not a mesh-convergence sequence, and the full
twelve-run matrix remains incomplete.

## Validation caveats

- All tests are self-verification against the thesis formulas; no independent implementation has cross-checked them.
- Cross-platform byte-identical determinism is not guaranteed (floating-point). Same toolchain + same inputs → bit-identical output.
- The executed py_fatigue comparison found its four-point rainflow method is not equivalent to HSA-UQ's thesis-specific convention; it is not evidence that the fatigue model matches experimental behavior.
- No experimental fatigue-life validation is claimed. The two refined FEA cases and their synthetic proportional load histories do not complete the thesis experiment.
