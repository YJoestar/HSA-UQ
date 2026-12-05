# HSA-UQ — Codebase Inventory

## Project structure (active tree: repository root `D:\HCU CQ\`)

The root `CMakeLists.txt` is the active build. A duplicate tree exists under `HSA-UQ/` (not built).

### Root layout

| Path | Purpose |
|------|---------|
| `CMakeLists.txt` | Active CMake project: `hsa_core` (static lib), `hsa-uq-cli`, `hsa-uq-desktop` (Qt 6), `hsa-uq-tests` (GoogleTest) |
| `CMakePresets.json` | `windows-release`, `windows-debug`, `core-only` presets |
| `include/hsa/` | Public headers for domain, application, infrastructure layers |
| `src/domain/` | Computational engine: extrapolation, rainflow, S-N, damage, thickness, robustness, mesh study, pipeline, configuration, verification, version |
| `src/application/` | Assessment orchestration service and repositories |
| `src/infrastructure/` | CSV I/O, JSON config, serialization, SHA-256, audit logging |
| `src/reporting/` | HTML/Plotly.js report generation |
| `src/cli/` | Command-line entry point |
| `src/gui/` | Qt 6 Widgets desktop application (main window, pages, widgets, plot widget, project model, theme system) |
| `src/gui/theme/` | Centralized theme: tokens, light/dark palettes, component styles, theme manager, contrast validator, UI acceptance |
| `tests/unit/` | GoogleTest unit/verification/integration tests |
| `schemas/` | Versioned JSON input schema |
| `datasets/` | Example stress-history CSV files |
| `examples/` | Example assessment configurations |
| `fea/` | FEA geometry, CalculiX decks, twelve-run experiment |
| `resources/` | Plotly.js (vendored), SVG icons, translations, branding, demo data |
| `scripts/windows/` | PowerShell build/test/package/bootstrap scripts |
| `docs/audit/` | This audit (created during this effort) |
| `.github/workflows/` | CI (Windows) |

### Duplicate tree: `HSA-UQ/`

Contains a complete but DIVERGENT CMake project with different target names and class structure:
- Libraries: `hsa_domain`, `hsa_infrastructure`, `hsa_application`, `hsa_reporting`, `nlohmann_json`
- Executables: `hsa-cli`, `hsa-tests`
- Headers under `HSA-UQ/include/hsa/` (different names: `assessment.hpp`, `audit.hpp`, `configuration.hpp`, `configuration_json.hpp`, `csv_io.hpp`, `damage.hpp`, `error.hpp`, `extrapolation.hpp`, `mesh_study.hpp`, `pipeline.hpp`, `rainflow.hpp`, `report.hpp`, `repositories.hpp`, `result.hpp`, `robustness.hpp`, `serialization.hpp`, `sha256.hpp`, `sn_curve.hpp`, `stress_history.hpp`, `thickness.hpp`, `verification.hpp`, `version.hpp`)
- Sources under `HSA-UQ/src/` mirroring the root tree

**Not built by the active root CMake.** Candidate for removal or consolidation.

### Domain layer (no Qt dependency)

| File | Responsibility |
|------|----------------|
| `extrapolation.hpp/.cpp` | IIW linear/quadratic extrapolation; exact rational weights (5/3, −2/3; 63/25, −56/25, 18/25); weight-sum validation; Lagrange weights for non-nominal distances |
| `rainflow.hpp/.cpp` | Thesis four-point rainflow + consecutive-half-cycles convention; reversal extraction; full cycle weight 1.0, half cycle 0.5; residual handling |
| `sn_curve.hpp/.cpp` | IIW FAT-class S-N curve; CA/VA branches; knee stress ΔσD; cut-off ΔσL; C1 = FAT^m1 × N_C; C2 = ΔσD^m2 × N_knee |
| `damage.hpp/.cpp` | Palmgren–Miner damage D = Σ n/N; per-bin contributions; criticality flag D ≥ 1 |
| `thickness.hpp/.cpp` | IIW thickness correction σ × (tref/t)^nt; applies only when t > tref; identity at t = tref |
| `stress_history.hpp/.cpp` | StressDataset with column mapping; timestamp monotonicity/non-finite validation; reversal extraction; plateau compression; interpolation at arbitrary ratios |
| `pipeline.hpp/.cpp` | Full assessment pipeline: extrapolation per sample → thickness correction → rainflow → Miner damage |
| `robustness.hpp/.cpp` | Reference-distance robustness study; nominal, corner, sampled evaluations; containment checks |
| `mesh_study.hpp/.cpp` | Mesh convergence analysis; GCI where applicable; monotonic detection |
| `configuration.hpp/.cpp` | Assessment configuration model; linear/quadratic/CA-VA/robustness settings |
| `verification.hpp/.cpp` | Analytical verification cases AV1–AV10 |
| `error.hpp/.cpp` | Error taxonomy: SchemaError, ConfigurationError, UnsupportedJointError, InputDataError, NumericalError, InternalError |
| `result.hpp/.cpp` | C++20-compatible Result<T, Error> abstraction (std::expected is C++23) |
| `pipeline.hpp/.cpp` | Full assessment pipeline orchestration |
| `version.hpp/.cpp` | Application version |
| `assessment.hpp/.cpp` | AssessmentService orchestration; AssessmentResult aggregation |

### Application layer

| File | Responsibility |
|------|----------------|
| `assessment_service.hpp/.cpp` | run(): validates configuration, builds SN curve, runs methods (linear/quadratic), runs robustness study, records SHA-256 provenance, compiler/build info |
| `repositories.hpp/.cpp` | Dataset and configuration repository abstractions |

### Infrastructure layer

| File | Responsibility |
|------|----------------|
| `csv_io.hpp/.cpp` | CSV parsing; strict numeric parsing; monotonic/duplicate timestamp rejection; column-length validation |
| `configuration_json.hpp/.cpp` | JSON schema validation; rejects user-supplied extrapolation weights; computes weights from method + distances |
| `serialization.hpp/.cpp` | Stable ordered serialization for deterministic audit |
| `sha256.hpp/.cpp` | SHA-256 file and content checksums |
| `audit.hpp/.cpp` | Deterministic + volatile audit records |

### GUI layer (Qt 6 Widgets)

| File | Responsibility |
|------|----------------|
| `main.cpp` | QApplication setup, theme/application initialization |
| `main_window.hpp/.cpp` | Main shell: sidebar navigation, toolbar, page stack, status bar |
| `pages.hpp/.cpp` | Overview, New Assessment, Import Dataset, Assessment Configuration, Run Assessment, Results, Sensitivity Analysis, Mesh Study, Benchmark Centre, Project History, Settings/About |
| `widgets.hpp/.cpp` | Reusable widgets: buttons, inputs, cards, tables, badges, status indicators |
| `project_model.hpp/.cpp` | Project data model; resource extraction (Plotly.js, license) |
| `plot_widget.hpp/.cpp` | Engineering plot widget |
| `theme/` | ThemeManager, ThemeTokens, LightTheme, DarkTheme, ComponentStyles, ContrastValidator, UiAcceptance |

### Reporting layer

| File | Responsibility |
|------|----------------|
| `report.hpp/.cpp` | HTML report generation with Plotly.js charts; offline operation; print-friendly CSS |

### CLI layer

| File | Responsibility |
|------|----------------|
| `main.cpp` | `run`, `validate`, `verify`, `info` subcommands |

### Tests

| File | Responsibility |
|------|----------------|
| `test_domain.cpp` | Domain unit tests (extrapolation, rainflow, S-N, damage, thickness, stress history, robustness) |
| `test_infrastructure.cpp` | CSV, JSON config, SHA-256 tests |
| `test_verification_runner.cpp` | Mandatory analytical verification AV1–AV10 |

### Identified issues (inventory)

1. Duplicate source tree `HSA-UQ/` — divergent, unbuilt
2. Dead code: `findMeshComparison`, `stringArrayOf`, `arrayOf` (report.cpp); `htmlEscape`, `originKind`, `originLabel` (pages.cpp)
3. Ignored `[[nodiscard]]` return: `extractResource` (project_model.cpp:589)
4. Stray CalculiX scratch files at root: `plate_fillet_1.0.*`, `-V.*`
5. No `.clang-tidy`; no compile_commands.json target; no ASan/UBSan preset
6. `.gitignore` excludes `-V.*` but not `plate_fillet_1.0.*` CalculiX scratch files
