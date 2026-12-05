# HSA-UQ — Regression Report

## Baseline (pre-audit)

- Debug build: PASS, 52/52 tests
- Release build: PASS, 52/52 tests
- UI acceptance: 18/18 PASS (light + dark)
- WCAG contrast: 50/theme, 0 failing

## Changes made during audit

| Change | Regression risk | Verification |
|--------|----------------|--------------|
| Removed dead code (report.cpp: arrayOf, stringArrayOf, findMeshComparison) | None (unused) | 52/52 tests pass; build clean |
| Removed dead code (pages.cpp: htmlEscape, originKind, originLabel) | None (unused) | 52/52 tests pass; build clean |
| Fixed ignored nodiscard (project_model.cpp: extractResource for license) | None (non-fatal resource) | 52/52 tests pass; build clean |
| Added stricter warnings (-Wshadow -Wnon-virtual-dtor -Wconversion -Wsign-conversion) to hsa_core | None (warnings only) | Build clean, 0 warnings |
| Added CMAKE_EXPORT_COMPILE_COMMANDS to presets | None (build config) | configure + build pass |
| Added .clang-tidy static analysis config | None (new file) | N/A (no clang-tidy installed) |

## Post-audit results

- Debug build: PASS, 0 warnings, 52/52 tests
- Release build: PASS, 0 warnings, 52/52 tests
- UI acceptance: 18/18 PASS (light + dark)
- WCAG contrast: 50/theme, 0 failing

## No regressions introduced

All changes were verified against the existing test suite. No analytical verification result changed. No test was removed or weakened.
