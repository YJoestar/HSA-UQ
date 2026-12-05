# Test Strategy

## Approach
- Preserve existing user work; run on dedicated branch `qa/release-campaign`.
- Establish baseline (existing 52 tests, CLI verify) before changes.
- Build a deterministic C++ QA runner (`qa/qa_runner.cpp`, target `hsa-qa-runner`) linked to `hsa_core` for high-volume property/mutation/e2e campaigns.
- Use seeded RNG (`std::mt19937` / `std::mt19937_64`) with master seed `0x485341554151` and per-case derived seeds recorded in failures.
- Fix root causes, add regression tests, rebuild, rerun affected campaigns.

## Campaigns
1. **Extrapolation properties** (25k): random affine/quadratic fields, weight-sum=1, nominal IIW weights, invalid-input rejection, NaN rejection.
2. **Rainflow properties** (25k): random finite histories (constant/monotonic/alternating/random-walk/sinusoidal/plateaus), non-negative ranges/cycles, bin/record consistency, reversals-vs-samples equivalence, non-finite rejection.
3. **SN/thickness properties** (15k): random valid SN params, FAT reference, knee continuity, cutoff/CA behavior, monotonicity, invalid-param rejection, thickness identity/formula.
4. **Miner properties** (15k): single-bin identity, split additivity, multi-bin sum, zero/below-cutoff behavior, critical flag.
5. **Pipeline metamorphic/e2e** (20k): random datasets through real `runPipeline` (linear/quadratic), finite/non-negative outputs, field recovery, constant-offset metamorphic, positive-scaling metamorphic, determinism.
6. **Assessment e2e** (10k): generated CSV+JSON configs through real `loadConfigurationFile`/`buildStressDataset`/`AssessmentService::run`, including comparison/linear/quadratic, VA/CA, robustness-enabled subset, determinism check.
7. **CSV mutation** (60k): mutated/truncated/invalid CSV inputs; property = no crash/unhandled exception, parse/build returns ok or structured error.
8. **JSON mutation** (40k): mutated configs; property = parse/validate returns ok or structured error, no crash.
9. **Fault injection** (18 targeted): missing files, empty/ragged/NaN/Inf/duplicate/non-monotonic CSV, missing config fields, wrong schema, bad rainflow convention, unsupported joint, negative thickness, malformed JSON.
10. **Report/CLI smoke**: demo assessment report generation + offline HTML checks; CLI validate/verify/bad-config exit codes.
11. **GUI self-test**: existing `hsa-uq-desktop --ui-self-test` (18 checks).

## Limitations
- No 4/8-hour soak.
- No automated randomized Qt GUI state-machine (1000 sequences).
- No real CalculiX/Gmsh FEA execution.
- No visual pixel regression for charts; report checks were structural.
- Mutation campaigns are random but not coverage-guided libFuzzer/AFL.
- Service-level e2e uses in-memory/service calls (real domain pipeline) but not GUI-driven.
