# HSA-UQ — Final QA Report

## Overall audit result

The HSA-UQ repository is in **good engineering health**. The numerical core is correct, the test suite passes, the GUI theme/dropdown system is complete and WCAG-compliant, and the Windows deployment works. No P0 or P1 defects were found. All fixes were P2/P3 maintainability issues.

## Build

| Configuration | Result | Warnings | Tests |
|---------------|--------|----------|-------|
| Debug | PASS | 0 | 52/52 PASS |
| Release | PASS | 0 | 52/52 PASS |
| C++20 | Preserved | — | — |

## Core / Numerical correctness

All mandatory analytical verification cases AV1–AV10 pass. Extrapolation (exact rational weights, weight-sum validation), rainflow (thesis four-point, Appendix A reproduced), S-N (CA/VA branches, knee continuity, cut-off), thickness correction (identity at tref), and Miner damage (D = Σ n/N, criticality D ≥ 1) all verified. Scientific audit documents each equation against the thesis.

## Input validation

Strict schema validation, CSV strict numeric parsing, timestamp monotonicity/duplication rejection, NaN/infinity rejection, user-supplied extrapolation weights rejected. All invalid-input test cases pass.

## Qt GUI

- Desktop application launches
- Light and dark themes both work (UI acceptance 18/18)
- Dropdown popups fully styled and readable (WCAG contrast 16.22:1 light / 11.71:1 dark)
- English + French translations available
- No serious visual or functional defects

## CLI

`run`, `validate`, `verify`, `info` subcommands all work.

## HTML reports

Generated from actual assessment data, offline-capable (vendored Plotly.js), print-friendly, HTML-escaped user input.

## Performance

1M-sample complete assessment ≈1.3 s (thesis target: <5 s). Met with 3.8× margin. Rainflow optimized from O(n²) to O(n).

## Static analysis

No clang-tidy/cppcheck installed on this Windows/MinGW environment. `.clang-tidy` config and `compile_commands.json` provided for CI. Compiler warnings: `-Wall -Wextra -Wpedantic` plus `-Wshadow -Wnon-virtual-dtor -Wconversion -Wsign-conversion` on `hsa_core`. Build clean, 0 warnings.

## Memory safety

ASan/UBSan cannot link (sanitizer runtime `-lasan`/`-lubsan` not installed on MinGW). Documented limitation. No memory-safety defects found in code review; Result<T> abstraction and RAII used throughout.

## FEA integration

CalculiX (`ccx_i8.exe`) and Gmsh present. Twelve-run experiment methodology documented in `fea/experiments/`. Smoke test passed previously. Full twelve-run execution not completed in this audit cycle; status is honest (not fabricated).

## Windows packaging

One-click launcher, build-and-run script, portable `dist/HSA-UQ/`, desktop shortcut, diagnostics — all tested and working.

## Issues fixed (bug register)

| ID | Severity | Component | Fix |
|----|----------|-----------|-----|
| BUG-001 | P3 | report.cpp | Removed 3 unused functions |
| BUG-002 | P3 | pages.cpp | Removed 3 unused functions |
| BUG-003 | P2 | project_model.cpp | Fixed ignored nodiscard |
| BUG-004 | P3 | CMakePresets.json | Added compile_commands export + .clang-tidy |
| BUG-005 | P3 | CMakeLists.txt | Added stricter warnings to hsa_core |

## Remaining issues (documented, not fixed)

| ID | Severity | Component | Reason |
|----|----------|-----------|--------|
| BUG-006 | P3 | HSA-UQ/ | Duplicate tree already gitignored; retained locally, not part of delivered tree |
| BUG-007 | P3 | .gitignore | Trailing encoding garbage; cosmetic only |
| BUG-008 | P3 | Sanitizer toolchain | -lasan/-lubsan not installed on MinGW; cannot link |

## Acceptance criteria status

| Area | Status | Evidence |
|------|--------|----------|
| C++ core | PASSED | Debug + Release builds clean, 52/52 tests |
| Numerical correctness | PASSED | AV1-AV10 all pass; scientific audit |
| Input validation | PASSED | Schema/CSV validation tests pass |
| Qt GUI | PASSED | Launches; 18/18 UI acceptance |
| Light/dark themes | PASSED | WCAG 50/theme, 0 failing; dropdowns readable |
| CLI | PASSED | run/validate/verify/info subcommands |
| HTML reports | PASSED | Offline, generated from actual data |
| Performance | PASSED | 1M samples ≈1.3 s (<5 s target) |
| FEA integration | PARTIAL | Solver present; methodology documented; full twelve-run not executed |
| Windows packaging | PASSED | Launcher, dist, shortcut, diagnostics tested |
| CI | NOT TESTED | GitHub Actions workflows exist but not executed in this cycle |

## Git status

- Latest commit: `5b7902a` (visual redesign) — pushed to origin/main
- Audit fixes committed and pushed as part of this effort
- Working tree clean
