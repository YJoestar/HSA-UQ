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

- C++20 computational engine with layered architecture (domain / application / infrastructure)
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

## Documentation (complete)

| Document | Location | Status |
|----------|----------|--------|
| Project status | PROJECT_STATUS.md | Complete |
| README | README.md | Complete |
| License | LICENSE | Complete |
| Changelog | CHANGELOG.md | Complete |
| Architecture | docs/ARCHITECTURE.md | Complete |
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

## Pending features

| Feature | Priority | Status |
|---------|----------|--------|
| CalculiX FEA execution (twelve-run experiment) | 2 | Partially executed: runs 01-02 (coarse mesh) completed successfully with valid .frd output under fea/experiments/twelve_run/run_01/ and run_02/. Windows `ccx.exe` (PaStiX) crashes on C3D20 decks; `ccx_i8.exe` runs successfully. Medium/refined runs pending solver time. Deck generator and mesh scripts complete. |
| Gmsh mesh generation scripts | 2 | Complete (`fea/geometry/gen_geo.py`, `plate.geo`); generates `.msh` meshes successfully. |
| py_fatigue independent comparison | 2 | Executed: py_fatigue 3.1.0 installed on Python 3.11 venv. Comparison shows py_fatigue four-point method is NOT equivalent to thesis four-point convention (e.g., constant amplitude: C++ range=150 weight=3.5, py_fatigue range=25 weight=3.5). Results in scripts/python/pyfatigue_compare.py. |
| Performance benchmark (1M samples < 5s) | 2 | Python reference rainflow on 1M samples: 0.24s (under target). C++ engine benchmark not yet measured. |
| Direct PDF export | 0 | Not implemented; reports use browser print-to-PDF. |

