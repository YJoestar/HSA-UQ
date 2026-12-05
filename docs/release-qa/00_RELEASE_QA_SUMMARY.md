# HSA-UQ Release QA Summary

## Scope
Independent release QA campaign executed on 2026-12-05 (local workspace) against `HSA-UQ` (C++20/Qt6) on Windows (MSYS2 ucrt64, g++). Campaign focused on deterministic + randomized numerical/property testing, end-to-end assessment execution, CSV/JSON mutation, fault injection, CLI/report smoke, and GUI self-test.

## Environment
- OS: Windows (win32)
- Compiler: GCC (MSYS2 ucrt64) / project built with CMake+Ninja
- Build dir used: `build/Release`
- Baseline existing tests: 52/52 passed before changes
- Post-fix tests: 54/54 passed (2 regression tests added)

## Actual Campaign Statistics

| Metric | Actual value |
|---|---:|
| Numerical scenarios generated (property campaigns) | 100,000 |
| Numerical scenarios executed | 100,000 |
| Property/invariant assertions (all campaigns) | 16,852,640 |
| Full assessment scenarios (service-level e2e) | 10,000 |
| CSV/JSON mutations | 100,000 (60,000 CSV + 40,000 JSON) |
| GUI randomized sequences | 0 (not automated; GUI self-test executed) |
| GUI actions (randomized) | 0 |
| Fault-injection scenarios | 18 (targeted) |
| Soak duration | Not executed (no 4/8h soak). Repeated core runs: 10,000 e2e assessments in campaign + existing soak not performed. |
| FEA tests | BLOCKED/NOT TESTED (no CalculiX/Gmsh execution campaign run in this session; see FEA report) |
| Curve validations | Report/plot generation smoke only; no pixel-level visual regression of all chart types |
| Report validations | 1 demo offline report generated and checked for key invariants (Plotly present, no external script) |
| Crashes | 0 observed |
| Hangs/timeouts | 0 observed |
| Unique product defects found | 2 |
| Fixed defects | 2 |
| Remaining product defects (P0/P1) | 0 known from executed campaigns |

## Defects Found and Fixed
1. **QA-001 (P2, validation/config): Unknown `rainflow_convention` silently accepted.** `parseRainflowConvention()` defaulted to `thesis_four_point` for unknown values; validation did not reject unknown strings. Fix: return `Result<RainflowConvention>` and reject unknown values; added validation in config validation; added regression test `ConfigurationJson.RejectsUnknownRainflowConvention`.
2. **QA-002 (P3, API consistency/rainflow): `countSamples({})` rejected empty input while `countReversals({})` accepted empty.** `extractReversals()` returned error on empty samples, making `countSamples` inconsistent. Fix: `extractReversals()` returns empty vector for empty input; added regression test `Rainflow.EmptySamplesProduceNoCycles`.

## Release Status

| Component | Result |
|---|---|
| C++ computational core | PASSED (campaigns executed, no failures) |
| Mathematical correctness | PASSED for exercised invariants/oracles; not a formal proof |
| Monte Carlo campaign | PASSED (100k numerical + 10k e2e + 100k mutations executed, 0 failures) |
| Data integrity | PASSED for exercised cases (deterministic checksums/audit paths exercised in existing tests) |
| CSV/JSON validation | PASSED (100k mutations, 0 crashes/unhandled escapes; invalid inputs rejected or safely handled) |
| Assessment pipeline | PASSED (10k service-level scenarios) |
| Rainflow | PASSED for exercised properties; convention typo defect fixed |
| S-N calculations | PASSED for exercised properties |
| Miner damage | PASSED for exercised properties |
| Sensitivity analysis | PARTIAL (robustness exercised in e2e subset; no dedicated 20k robustness-only campaign) |
| Qt desktop application | PARTIAL (UI self-test passed; no automated randomized GUI workflow campaign) |
| Randomized GUI workflows | NOT TESTED (no Qt Test state-machine harness implemented) |
| FEA execution | BLOCKED/NOT TESTED (no CalculiX/Gmsh run in this session) |
| FEA results visualization | NOT TESTED (no real FEA output; GUI self-test only) |
| Scientific curves | PARTIAL (report generation smoke; no full visual/data-point audit across all chart types) |
| Offline HTML reports | PARTIAL (demo report generated, key checks passed) |
| Performance | PARTIAL (campaign runtimes recorded; no large-dataset/soak profiling) |
| Windows deployment | PARTIAL (Release binaries present and smoke-run; no clean packaged install test outside build dir) |

## Verdict
**NOT RELEASE READY**

Mandatory gaps remain unproven in this session: no automated randomized GUI workflow campaign (1000 sequences), no 4/8-hour soak, no real FEA solver execution/visual verification, no full chart-data visual audit, no packaged Windows install smoke outside build dir. Executed numerical/mutation/e2e campaigns passed with 0 failures after fixes.
