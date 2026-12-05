# Property Test Report

## Result
All executed property campaigns passed after fixes.

| Campaign | Generated | Executed | Passed | Failed | Assertions | Assertion failures | Seconds |
|---|---:|---:|---:|---:|---:|---:|---:|
| extrapolation_properties | 25000 | 25000 | 25000 | 0 | 445013 | 0 | 0.109 |
| rainflow_properties | 25000 | 25000 | 25000 | 0 | 2100293 | 0 | 0.200 |
| sn_thickness_properties | 15000 | 15000 | 15000 | 0 | 380790 | 0 | 0.061 |
| miner_properties | 15000 | 15000 | 15000 | 0 | 126090 | 0 | 0.011 |
| pipeline_metamorphic_e2e | 20000 | 20000 | 20000 | 0 | 13649056 | 0 | 1.078 |
| assessment_e2e | 10000 | 10000 | 10000 | 0 | 131967 | 0 | 113.728 |
| csv_mutation | 60000 | 60000 | 60000 | 0 | 11349 | 0 | 0.330 |
| json_mutation | 40000 | 40000 | 40000 | 0 | 8038 | 0 | 0.516 |
| fault_injection | 18 | 18 | 18 | 0 | 26 | 0 | 0.029 |
| report_cli_smoke | 4 | 4 | 4 | 0 | 18 | 0 | 0.518 |

Totals: 210,022 generated/executed/passed, 0 failed, 16,852,640 assertions, 0 assertion failures, 116.58s.

## Properties exercised
- Extrapolation: affine/quadratic field recovery, weight sum = 1, nominal IIW weights, invalid ratio rejection, NaN rejection.
- Rainflow: non-negative ranges/cycles, finite outputs, bin/record total consistency, full/half count consistency, empty/constant => zero cycles, samples-vs-reversals equivalence, non-finite rejection.
- S-N/thickness: parameter validity, FAT gives N_C, knee continuity, cutoff/CA behavior, monotonic damage/life, invalid-parameter rejection, thickness identity/formula/bounds.
- Miner: single-bin identity, split additivity, multi-bin sum, zero/below-cutoff behavior, critical flag consistency.
- Pipeline metamorphic: real pipeline success on valid inputs, finite/non-negative outputs, range consistency, linear/quadratic field recovery, constant-offset invariance of ranges/cycle totals and shifted stresses, positive scaling of stresses/ranges, determinism.
- Assessment e2e: real config+CSV+AssessmentService execution, finite/non-negative damage/ranges/cycles, robustness presence when enabled, determinism.

## Defects exposed by campaigns
- Rainflow empty-samples inconsistency (found during smoke run) — fixed.
- Config rainflow convention typo acceptance (found during manual/adversarial check) — fixed.

## Not covered
- Long-duration soak, GUI randomized workflows, real FEA solver runs, visual chart pixel correctness, platform-independent RNG reproducibility.
