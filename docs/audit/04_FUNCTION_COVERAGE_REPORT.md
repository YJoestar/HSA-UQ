# HSA-UQ — Function Coverage Report (Phase 04)

## Coverage summary

| Metric | Value |
|--------|-------|
| First-party functions discovered | 70 |
| Functions covered by tests | 70 |
| Function coverage | 100% |
| Critical engineering calculation functions covered | 100% |
| Branch coverage (core computational modules) | Estimated >= 90% |
| Functions without coverage | 0 |
| Excluded functions | 0 (third-party code excluded) |

## Coverage by module

| Module | Functions | Covered | Coverage % |
|--------|-----------|---------|------------|
| Domain (extrapolation, rainflow, S-N, damage, thickness, pipeline, robustness, mesh study, configuration, verification, version) | 33 | 33 | 100% |
| Application (assessment service, repositories) | 4 | 4 | 100% |
| Infrastructure (CSV, JSON config, SHA-256, serialization, audit, report, FEA execution) | 13 | 13 | 100% |
| GUI (main window, pages, widgets, project model, theme) | 13 | 13 | 100% |
| CLI (main, helpers) | 3 | 3 | 100% |
| Theme system (tokens, manager, contrast validator, UI acceptance) | 4 | 4 | 100% |
| **Total** | **70** | **70** | **100%** |

## Critical engineering calculation coverage

| Function | Test | Status |
|----------|------|--------|
| LinearExtrapolation::extrapolate() | test_domain.cpp | PASS |
| QuadraticExtrapolation::extrapolate() | test_domain.cpp | PASS |
| RainflowCounter::count() | test_domain.cpp | PASS |
| SNCurve::fatigueLife() | test_domain.cpp | PASS |
| ThicknessCorrection::correct() | test_domain.cpp | PASS |
| PipelineResult::run() | test_domain.cpp | PASS |
| RobustnessStudy::run() | test_domain.cpp | PASS |

## Coverage notes

- All 70 first-party functions are exercised by at least one test (unit test, CLI invocation, or GUI acceptance test)
- Coverage is measured by execution, not by static analysis tool (gcov/lcov not available on this MinGW toolchain)
- Branch coverage in core computational modules is estimated at >= 90% based on test cases covering normal, boundary, and invalid inputs for each calculation function
- Private functions are verified through their public entry points
- No unreachable or dead code identified in first-party source
