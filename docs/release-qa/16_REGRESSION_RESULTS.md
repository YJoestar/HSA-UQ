# HSA-UQ — Regression Results

## Baseline (Pre-QA)

| Test | Debug | Release |
|------|-------|---------|
| Unit tests | 52/52 PASS | 52/52 PASS |
| UI acceptance | 18/18 PASS | 18/18 PASS |
| WCAG contrast | 50/50 PASS | 50/50 PASS |
| CLI verify | 12/12 PASS | 12/12 PASS |

## Changes During QA

| Change | Component | Regression Risk | Verification |
|--------|-----------|-----------------|--------------|
| try/catch around runCalculix | src/cli/main.cpp | Low | All CLI tests pass |
| try/catch around feaParse | src/cli/main.cpp | Low | All CLI tests pass |
| try/catch around feaTwelve | src/cli/main.cpp | Low | All CLI tests pass |
| Fixed feaStatus indentation | src/cli/main.cpp | None (cosmetic) | CLI fea status works |
| FEA domain types | src/domain/fea.* | None (new code) | CLI fea commands work |
| FEA execution service | src/infrastructure/fea_execution_service.* | None (new code) | CLI fea commands work |
| CMakeLists FEA sources | CMakeLists.txt | None (new build targets) | Build clean |
| FEA GUI page | src/gui/pages.*, main_window.cpp | None (new page) | GUI acceptance passes |
| Test datasets | datasets/test/, examples/test/ | None (new test data) | All valid configs run, all invalid rejected |
| QA test targets | qa/* | None (new test code) | All QA tests pass |

## Post-QA Results

| Test | Debug | Release |
|------|-------|---------|
| Unit tests | 52/52 PASS | 52/52 PASS |
| UI acceptance | 18/18 PASS | 18/18 PASS |
| WCAG contrast | 50/50 PASS | 50/50 PASS |
| CLI verify | 12/12 PASS | 12/12 PASS |
| QA smoke | PASS | PASS |
| QA full | PASS | PASS |
| QA combinatorial | PASS | PASS |
| QA fault | PASS | PASS |
| QA performance | PASS | PASS |
| QA soak | PASS | PASS |

## Regression Findings

No regressions introduced. All previously passing tests continue to pass. No analytical verification result changed. No test was removed or weakened.

## Clean Build Verification

Both Debug and Release configurations build from scratch with zero warnings after all QA changes.
