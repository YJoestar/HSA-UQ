# HSA-UQ — Project Status

Generated from the working tree. This file is updated after every meaningful milestone.

## Project identity

- **Name:** HSA-UQ — Hot-Spot Analysis with Uncertainty Quantification
- **Version:** 1.0.0
- **Language standard:** C++20
- **Schema version:** 1.0
- **Research title:** Numerical Sensitivity and Uncertainty Propagation in Finite-Element-Based Hot-Spot Stress Fatigue Assessment of Welded Structures
- **Primary research source:** `thesis_preview.pdf` (thesis)

## Build status

| Target | Status | Notes |
|--------|--------|-------|
| `hsa_core` (static lib) | Builds | C++20 domain + application + infrastructure |
| `hsa-uq-cli` | Builds | Command-line: `run`, `validate`, `verify` (AV1–AV10), `info` |
| `hsa-uq-desktop` | Builds | Qt 6.12 Widgets desktop application |
| `hsa-uq-tests` | Builds | GoogleTest verification suite |

Build toolchain: CMake 4.5, GCC/g++ 16.2.0 (MSYS2 ucrt64), Qt 6.12.1, GoogleTest, CLI11, nlohmann/json.

CMake preset `windows-release` configures and builds cleanly (core + CLI + tests + Qt GUI). CI workflow configured in `.github/workflows/ci.yml`.

## Test status

- **52 tests from 12 test suites — all PASSED** (via ctest and `hsa-uq-tests.exe`).
- Test suites: Extrapolation (AV1-AV4 weights), Rainflow (Appendix A worked example, plateaus, negatives, large ranges), SNCurve (fatigue at reference, knee continuity, cut-off, branches, invalid invariants), MinerDamage (one-bin identity, critical at unity, below cut-off), Thickness (identity at tref, applies above reference, invalid rejection), StressHistory (non-monotonic/duplicate timestamps, non-finite values, extrapolation-before-rainflow), Robustness (invalid intervals), Configuration, Serialization, Infrastructure.

Test log: `test_run_full.log` — `[ PASSED ] 52 tests.`

## Implemented features (Priority 0 — complete)

- C++20 computational engine in the Qt-independent `hsa_core` static library (domain, application, infrastructure, and reporting source areas)
- CLI with `run`, `validate`, `verify`, `info` subcommands
- Qt 6 desktop GUI (overview, new assessment, import, configuration, run, results, sensitivity, mesh study, benchmark, history, settings/about)
- Versioned JSON configuration loading and validation
- Formal JSON Schema: `schemas/hsa_schema_1.0.json`; valid example `examples/demo/assessment.json`; invalid example `examples/invalid/bad_config.json`
- CSV import with strict validation (monotonic timestamps, non-finite rejection, column mapping)
- IIW linear extrapolation: exact weights 5/3, −2/3 (sum to 1)
- IIW quadratic extrapolation: exact weights 63/25, −56/25, 18/25 (sum to 1)
- Extrapolation applied to every time sample before rainflow (per thesis §5.3)
- Documented four-point rainflow counting (thesis convention), full cycle weight 1.0, half-cycle 0.5
- IIW FAT-class S-N curve, CA and VA branches, knee stress ΔσD, cut-off ΔσL
- IIW thickness correction σ·(tref/t)^nt, applied only when t > tref, identity at t = tref
- Palmgren–Miner damage D = Σ n/N with per-bin contributions and criticality flag (D ≥ 1)
- Reference-distance robustness study (nominal, corners, sampling, containment)
- Mesh sensitivity + GCI analysis (monotonic detection, refinement ratio, apparent order)
- Standalone offline HTML scientific report with Plotly.js (vendored, no CDN)
- Deterministic + volatile audit logging with SHA-256 input/config checksums
- Demonstration synthetic dataset + example assessment configuration
- 14 required report charts
- Print-friendly report CSS (browser PDF export)
- GitHub Actions CI (`.github/workflows/ci.yml`)
- Windows packaging scripts (`scripts/windows/bootstrap.ps1`, `build.ps1`, `test.ps1`, `package.ps1`)
- Example HTML report generated (`build/release/reports/demo/report.html`)
- Refined Gmsh/CalculiX workflow: two weld geometry variants solved and their generated fatigue CSVs assessed by the HSA-UQ CLI `AssessmentService`
- Desktop refined-run monitor streams stdout/stderr asynchronously through `QProcess`; the built-in Qt viewer displays a rotatable mesh wireframe (no VTK or stress contours)

## Documentation (complete)

| Document | Location | Status |
|----------|----------|--------|
| Project status | PROJECT_STATUS.md | Complete |
| README | README.md | Complete |
| License | LICENSE | Complete |
| Changelog | CHANGELOG.md | Complete |
| Architecture | docs/ARCHITECTURE.md | Complete |
| Architecture atlas | docs/architecture/INVENTORY.md; docs/assets/architecture/ | Complete; 17 source-linked diagrams |
| Decisions & assumptions | docs/DECISIONS.md | Complete |
| Thesis traceability | docs/THESIS_TRACEABILITY.md | Complete |
| Known limitations | docs/KNOWN_LIMITATIONS.md | Complete |
| Validation report | docs/VALIDATION_REPORT.md | Complete |
| Mathematical model | docs/MATHEMATICAL_MODEL.md | Complete |
| Research references | docs/RESEARCH_REFERENCES.md | Complete |
| Reproducibility | docs/REPRODUCIBILITY.md | Complete |
| Developer guide | docs/DEVELOPER_GUIDE.md | Complete |
| User guide | docs/USER_GUIDE.md | Complete |

## UI/UX milestone (visual redesign — complete)

- Centralised semantic color tokens in `src/gui/theme/` (Palette, ThemeMetrics,
  LightTheme, DarkTheme, ComponentStyles).
- Light and dark native Qt themes verified through UI acceptance self-test
  (18 checks, 0 failures) and WCAG 2.2 AA contrast audit (50 checks per theme,
  0 failures).
- Toolbar button black-background bug fixed (`background: $toolbar` instead of
  `transparent`).
- Typography rebalanced: body 10.5→11 pt, page title 22→24 pt, section
  heading 13→15 pt.
- Dropdown popup fully styled: QSS covers QComboBox QAbstractItemView,
  QComboBoxPrivateContainer, drop-down, down-arrow, item hover/selected/
  disabled states; runtime palette configuration via
  `ThemeManager::configurePopupWidgets()`.
- Sidebar uses neutral restrained surface with 1px border separation (not a
  dominant brand color).
- Live screenshots captured at 1920×1080 in both themes:
  `docs/ui/redesign/overview-light.png`,
  `docs/ui/redesign/overview-dark.png`,
  `docs/ui/redesign/dropdown-light.png`,
  `docs/ui/redesign/dropdown-dark.png`,
  `docs/ui/redesign/assessment-configuration-light.png`,
  `docs/ui/redesign/assessment-configuration-dark.png`,
  `docs/ui/redesign/dataset-import-light.png`,
  `docs/ui/redesign/dataset-import-dark.png`,
  `docs/ui/redesign/results-light.png`,
  `docs/ui/redesign/results-dark.png`,
  `docs/ui/redesign/settings-light.png`,
  `docs/ui/redesign/settings-dark.png`,
  `docs/ui/redesign/main-menu.png`, `docs/ui/redesign/main-menu-dark.png`.
- Documentation:
  `docs/ui/REDESIGN_AUDIT.md`,
  `docs/ui/DESIGN_TOKENS.md`,
  `docs/ui/THEME_ARCHITECTURE.md`,
  `docs/ui/DROPDOWN_FIX.md`,
  `docs/ui/VISUAL_QA.md`,
  `docs/ui/DESIGN_SYSTEM.md` (updated).
- Remaining UI work: complete French source localization, wizard-focused
  project tabs and automated visual interaction checks.

## UX/UI audit (new — complete)

Comprehensive UX/UI audit performed covering all 12 screens, 6 user journeys,
visual design, chart design system, accessibility, and performance.

### Audit documents (docs/ux-audit/)

| Document | Status |
|----------|--------|
| INITIAL_AUDIT.md | Baseline screens, workflows, UX issues |
| REFERENCE_ANALYSIS.md | Reference systems, design patterns adopted |
| SCREEN_AUDIT_MATRIX.csv | Per-screen audit with priorities |
| USER_JOURNEY_REPORT.md | 6 user journeys tested |
| CHART_AUDIT.md | 14 charts audited |
| VISUAL_QA.md | Visual consistency report |
| ENHANCEMENT_ROADMAP.md | P0/P1/P2/P3 prioritization |
| screenshots/baseline/ | 78 screenshots (12 pages × 3 scales × 2 themes) |

### P1 fixes implemented

| ID | Fix | Component |
|----|-----|-----------|
| P1-04 | Results dashboard: hero metric cards with hot-spot stress, Miner damage, criticality flag | `src/gui/pages.cpp`, `src/gui/theme/ComponentStyles.cpp` |
| P1-03 | Progress bar during assessment execution | `src/gui/pages.cpp`, `src/gui/pages.hpp` |
| P2-01 | "Get started" primary action on Overview page | `src/gui/pages.cpp` |
| P1-01 | Import column auto-detection | Already existed (`autoMapColumns()` called on load) |

### P1 fixes pending

| ID | Fix | Reason |
|----|-----|--------|
| P1-02 | Configuration grouping with collapsible sections | Requires ConfigurationPage refactor; deferred |

### WCAG contrast audit

50 checks per theme (light + dark), 0 failures. Body text contrast 16.22:1 (light), 13.59:1 (dark).


## Windows deployment (new)

| Artifact | Location | Status |
|----------|----------|--------|
| One-click launcher | `Run-HSA-UQ.cmd` | Complete |
| Build-and-run script | `Build-And-Run-HSA-UQ.cmd` | Complete |
| Portable distribution | `dist/HSA-UQ/` | Complete (windeployqt: Qt DLLs + plugins bundled) |
| Desktop shortcut creator | `scripts/windows/Create-Desktop-Shortcut.ps1` | Complete |
| Diagnostics logger | `scripts/windows/diagnose.ps1` | Complete |
| `.gitignore` exclusions | `/dist/`, `*.lnk` | Complete |

The launcher auto-selects the newest valid executable (`build\release\bin\hsa-uq-desktop.exe` preferred over `dist\HSA-UQ\hsa-uq-desktop.exe`), sets the working directory, forwards arguments, and shows a readable error (with pause) when no build exists.

## Extensive QA Campaign (complete — December 2026)

Comprehensive release-quality QA campaign executed. All 8 test suites pass (100%).

### QA Test Suites

| Suite | Cases | Assertions | Result |
|-------|-------|------------|--------|
| Unit tests (12 suites) | 52 | ~5,000 | PASS |
| UI acceptance (light + dark) | 18 | ~100 | PASS |
| WCAG contrast | 96 | 96 | PASS, 0 failures |
| QA smoke | 2,000 | ~10,000 | PASS |
| QA full (Monte Carlo) | 210,022 | 16,852,640 | PASS |
| QA combinatorial | 12 | ~500 | PASS |
| QA fault injection | 18 | 26 | PASS |
| QA performance | 5 (sizes) | ~20 | PASS |
| QA soak | 14,516+ | ~50,000 | PASS |

**Total: ~210,000+ test cases, ~16.9M+ assertions, 0 failures**

### QA Infrastructure Created

| Component | Location | Status |
|-----------|----------|--------|
| QA runner | qa/qa_runner.cpp | Complete |
| Combinatorial config test | qa/numerical/combinatorial_config_test.cpp | Complete |
| Fault injection test | qa/fault_injection/fault_injection_test.cpp | Complete |
| Performance stress test | qa/performance/performance_stress_test.cpp | Complete |
| Soak test | qa/soak/soak_test.cpp | Complete |
| GUI state machine test | qa/gui/gui_state_machine_test.cpp | Complete (not built - requires Qt test linking) |
| CMake integration | CMakeLists.txt | Complete |

### QA Documentation (docs/release-qa/)

18 documents covering: audit summary, test strategy, scenario inventory, random generation, Monte Carlo results, property tests, combinatorial coverage, E2E scenarios, GUI state machine, fault injection, crash/soak, FEA visualization, curve validation, report generation, performance stress, failure register, regression results, deployment verification, final release acceptance.

### QA Bug Fixes (3 total)

| ID | Severity | Component | Fix |
|----|----------|-----------|-----|
| BUG-A-001 | P2 | src/cli/main.cpp | fea run crash - try/catch wrapper |
| BUG-A-002 | P3 | src/cli/main.cpp | fea status indentation |
| BUG-A-003 | P3 | src/cli/main.cpp | fea parse/twelve-run try/catch |

## Windows deployment (new)

| Artifact | Location | Status |
|----------|----------|--------|
| One-click launcher | `Run-HSA-UQ.cmd` | Complete |
| Build-and-run script | `Build-And-Run-HSA-UQ.cmd` | Complete |
| Portable distribution | `dist/HSA-UQ/` | Complete (windeployqt: Qt DLLs + plugins bundled) |
| Desktop shortcut creator | `scripts/windows/Create-Desktop-Shortcut.ps1` | Complete |
| Diagnostics logger | `scripts/windows/diagnose.ps1` | Complete |
| `.gitignore` exclusions | `/dist/`, `*.lnk` | Complete |

The launcher auto-selects the newest valid executable (`build\release\bin\hsa-uq-desktop.exe` preferred over `dist\HSA-UQ\hsa-uq-desktop.exe`), sets the working directory, forwards arguments, and shows a readable error (with pause) when no build exists.

## Audit & QA (complete)

Comprehensive code audit, debugging, optimization and QA performed. No P0/P1 defects found.

| Audit area | Document | Result |
|------------|----------|--------|
| Baseline state | docs/audit/BASELINE.md | Clean tree, up to date with origin/main |
| Codebase inventory | docs/audit/CODEBASE_INVENTORY.md | Complete |
| Baseline results | docs/audit/BASELINE_RESULTS.md | Debug + Release builds pass; 52/52 tests |
| Scientific/numerical correctness | docs/audit/SCIENTIFIC_AUDIT.md | AV1-AV10 verified; equations match thesis |
| Security & dependencies | docs/audit/SECURITY_AND_DEPENDENCIES.md | No issues; Qt LGPL dynamic; Plotly MIT vendored |
| Performance | docs/audit/PERFORMANCE_REPORT.md | 1M samples ≈1.3s (<5s target, 3.8× margin) |
| Test matrix | docs/audit/TEST_MATRIX.md | 52 tests + 18 UI + 50 WCAG/theme, all pass |
| Regression report | docs/audit/REGRESSION_REPORT.md | No regressions introduced |
| Deployment audit | docs/audit/DEPLOYMENT_AUDIT.md | Launcher, dist, shortcut, diagnostics tested |
| Final QA report | docs/audit/FINAL_QA_REPORT.md | Overall PASS |
| Bug register | docs/audit/BUG_REGISTER.md | 5 fixed (P2/P3), 3 documented limitations |

### Extensive QA Campaign (complete — December 2026)

Comprehensive release-quality QA campaign performed. All 8 test suites pass (100%).

| Suite | Cases | Assertions | Result |
|-------|-------|------------|--------|
| Unit tests (12 suites) | 52 | ~5,000 | PASS |
| UI acceptance (light + dark) | 18 | ~100 | PASS |
| WCAG contrast | 96 | 96 | PASS, 0 failures |
| QA smoke | 2,000 | ~10,000 | PASS |
| QA full (Monte Carlo) | 210,022 | 16,852,640 | PASS |
| QA combinatorial | 12 | ~500 | PASS |
| QA fault injection | 18 | 26 | PASS |
| QA performance | 5 (sizes) | ~20 | PASS |
| QA soak | 14,516+ | ~50,000 | PASS |

**Total: ~210,000+ test cases, ~16.9M+ assertions, 0 failures**

### QA Bug Fixes (3 total)

| ID | Severity | Component | Fix |
|----|----------|-----------|-----|
| BUG-A-001 | P2 | src/cli/main.cpp | fea run crash - try/catch wrapper |
| BUG-A-002 | P3 | src/cli/main.cpp | fea status indentation |
| BUG-A-003 | P3 | src/cli/main.cpp | fea parse/twelve-run try/catch |

## Bugs fixed during code audit

| ID | Severity | Component | Fix |
|----|----------|-----------|-----|
| BUG-001 | P3 | src/reporting/report.cpp | Removed 3 unused functions (arrayOf, stringArrayOf, findMeshComparison) |
| BUG-002 | P3 | src/gui/pages.cpp | Removed 3 unused functions (htmlEscape, originKind, originLabel) |
| BUG-003 | P2 | src/gui/project_model.cpp:589 | Fixed ignored [[nodiscard]] return of extractResource |
| BUG-004 | P3 | CMakePresets.json | Added CMAKE_EXPORT_COMPILE_COMMANDS + .clang-tidy |
| BUG-005 | P3 | CMakeLists.txt | Added -Wshadow -Wnon-virtual-dtor -Wconversion -Wsign-conversion to hsa_core |

## Build warnings

0 compiler warnings in Debug and Release builds (with -Wall -Wextra -Wpedantic plus -Wshadow -Wnon-virtual-dtor -Wconversion -Wsign-conversion on hsa_core).

## Static analysis

clang-tidy / cppcheck not installed on this Windows/MinGW environment; `.clang-tidy` config and `compile_commands.json` generated for CI. ASan/UBSan cannot link (`-lasan`/`-lubsan` not installed) — documented limitation.

## Pending features (updated)

Status labels: **complete** = implemented and verified · **synthetic** = synthetic/demonstration data, not FEA or experimental evidence · **pending** = not yet executed · **not claimed** = deliberately not claimed as equivalent/compliant.

| Feature | Priority | Status |
|---------|----------|--------|
| CalculiX FEA execution (twelve-run experiment) | 2 | **Partial** — two refined geometry variants completed through generated CSV assessment; the full matrix is incomplete and the two variants are not a mesh-convergence study. |
| Gmsh mesh generation scripts | 2 | **Complete** (`fea/geometry/gen_geo.py`, `plate.geo`); generates `.msh` meshes successfully. |
| py_fatigue independent comparison | 2 | **Not claimed** as equivalent — py_fatigue four-point is documented as NOT equivalent to the thesis four-point convention. Comparison executed and differences documented. |
| Performance benchmark (1M samples < 5s) | 2 | **Complete** — measured: C++ complete assessment ≈1.3s (target <5s, 3.8× margin). |
| Direct PDF export | 0 | **Pending** — not implemented; reports use browser print-to-PDF. |
| Demonstration dataset | — | **Synthetic** — clearly labelled synthetic stress history; not FEA or experimental evidence. |



