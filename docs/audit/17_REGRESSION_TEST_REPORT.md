# HSA-UQ — Regression Test Report (Phase 17)

## Baseline (pre-audit)

| Test | Debug | Release |
|------|-------|---------|
| Unit tests | 52/52 PASS | 52/52 PASS |
| UI acceptance | 18/18 PASS | 18/18 PASS |
| WCAG contrast | 50/50 PASS | 50/50 PASS |
| CLI verify | 12/12 PASS | 12/12 PASS |

## Changes made during audit

| Change | Component | Regression risk | Verification |
|--------|-----------|-----------------|--------------|
| try/catch around `runCalculix` | `src/cli/main.cpp` | Low (new error handling) | All CLI tests pass |
| try/catch around `feaParse` | `src/cli/main.cpp` | Low (new error handling) | All CLI tests pass |
| try/catch around `feaTwelve` | `src/cli/main.cpp` | Low (new error handling) | All CLI tests pass |
| Fixed `feaStatus` indentation | `src/cli/main.cpp` | None (cosmetic) | CLI fea status works |
| FEA domain types | `src/domain/fea.*` | None (new code) | CLI fea commands work |
| FEA execution service | `src/infrastructure/fea_execution_service.*` | None (new code) | CLI fea commands work |
| CMakeLists FEA sources | `CMakeLists.txt` | None (new build targets) | Build clean |
| FEA GUI page | `src/gui/pages.*`, `main_window.cpp` | None (new page) | GUI acceptance passes |
| Test datasets | `datasets/test/`, `examples/test/` | None (new test data) | All valid configs run, all invalid rejected |

## Post-audit results

| Test | Debug | Release |
|------|-------|---------|
| Unit tests | 52/52 PASS | 52/52 PASS |
| UI acceptance | 18/18 PASS | 18/18 PASS |
| WCAG contrast | 50/50 PASS | 50/50 PASS |
| CLI verify | 12/12 PASS | 12/12 PASS |
| CLI run on valid configs | 6/6 PASS | 6/6 PASS |
| CLI rejection of invalid configs | 4/4 PASS | 4/4 PASS |
| CLI fea status | PASS | PASS |
| CLI fea run | PASS | PASS |
| CLI fea parse | PASS | PASS |

## Regression findings

No regressions introduced. All previously passing tests continue to pass. No analytical verification result changed. No test was removed or weakened.

## Clean build verification

Both Debug and Release configurations build from scratch with zero warnings after all audit changes.
