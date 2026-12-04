# HSA-UQ — Architecture

## Overview

HSA-UQ follows a layered architecture with inward dependency direction: Presentation → Application → Domain → Infrastructure. The domain layer (all engineering mathematics) is independent of Qt and GUI code, which enables independent unit testing.

```
Presentation (Qt 6 Widgets / CLI)
          ↓ uses
Application (orchestration, config, use cases, audit)
          ↓ uses
Domain (extrapolation, rainflow, S-N, thickness, Miner, robustness, mesh study)
          ↓ uses
Infrastructure (JSON, CSV, filesystem, SHA-256, logging, report generation)
```

## Domain layer (hsa_core, Qt-free)

| Component | Responsibility | Key file |
|-----------|----------------|----------|
| `Error` / `ErrorCode` | Error taxonomy (Schema, Configuration, UnsupportedJoint, InputData, Numerical, Internal) | `include/hsa/error.hpp` |
| `Result<T, Error>` | C++20-compatible value-or-error (std::expected is C++23) | `include/hsa/result.hpp` |
| `StressSample` / `StressHistory` | Time-ordered stress samples at one reference location | `include/hsa/stress_history.hpp` |
| `ReferencePoint` | x/t ratio + stress at a reference location | `include/hsa/extrapolation.hpp` |
| `ExtrapolationWeights` | Exact computational weights + separate rounded display values | `include/hsa/extrapolation.hpp` |
| `ExtrapolationStrategy` (abstract) | Extrapolation interface | `include/hsa/extrapolation.hpp` |
| `LinearExtrapolation` | IIW linear: 5/3, −2/3 | `src/domain/extrapolation.cpp` |
| `QuadraticExtrapolation` | IIW quadratic: 63/25, −56/25, 18/25 | `src/domain/extrapolation.cpp` |
| `RainflowCounter` | Documented four-point counting; full=1.0, half=0.5 | `include/hsa/rainflow.hpp` |
| `CycleHistogram` / `CycleRecord` / `CycleBin` | Counted cycles and bins | `include/hsa/rainflow.hpp` |
| `SNParameters` / `SNCurve` / `SNLife` | IIW FAT S-N, CA/VA branches, knee ΔσD, cut-off ΔσL | `include/hsa/sn_curve.hpp` |
| `ThicknessCorrection` | σ·(tref/t)^nt, t>tref only | `include/hsa/thickness.hpp` |
| `MinerDamageCalculator` / `DamageResult` | Palmgren–Miner D=Σn/N, criticality flag | `include/hsa/damage.hpp` |
| `RobustnessStudy` / `RobustnessResult` | Reference-distance nominal/corners/samples | `include/hsa/robustness.hpp` |
| `MeshStudyAnalyzer` / `GCIAnalysis` | Mesh sensitivity + GCI (gated on monotonicity) | `include/hsa/mesh_study.hpp` |

## Application layer

| Component | Responsibility | Key file |
|-----------|----------------|----------|
| `AssessmentConfiguration` | Full validated configuration (geometry, material, stress history, extrapolation, S-N, thickness, robustness) | `include/hsa/configuration.hpp` |
| `AssessmentResult` | Complete result: methods, comparison, robustness, hashes, audits | `include/hsa/assessment.hpp` |
| `AssessmentService` / `executeAssessmentFile` | Orchestrates load → validate → pipeline → report | `src/application/assessment_service.cpp` |
| `Repositories` | Dataset / configuration persistence | `src/application/repositories.cpp` |

## Infrastructure layer

| Component | Responsibility | Key file |
|-----------|----------------|----------|
| `configuration_json` | Load/validate JSON config (nlohmann ordered_json) | `src/infrastructure/configuration_json.cpp` |
| `csv_io` | Strict CSV reader (monotonic timestamps, non-finite rejection) | `src/infrastructure/csv_io.cpp` |
| `sha256` | SHA-256 input/config checksums | `src/infrastructure/sha256.cpp` |
| `audit` | Deterministic + volatile audit records | `src/infrastructure/audit.cpp` |
| `serialization` | JSON serialization of results/configuration | `src/infrastructure/serialization.cpp` |
| `report` | Offline HTML scientific report with Plotly.js | `src/reporting/report.cpp` |

## Presentation layer

| Component | Responsibility | Key file |
|-----------|----------------|----------|
| `main_window` | Main window, navigation, stacked pages | `src/gui/main_window.cpp` |
| `pages` | Assessment pages (overview, import, config, run, results, sensitivity, mesh, benchmark, history, settings) | `src/gui/pages.cpp` |
| `widgets` | Reusable GUI widgets | `src/gui/widgets.cpp` |
| `project_model` | In-memory project state | `src/gui/project_model.cpp` |
| `plot_widget` | Offline HTML chart display | `src/gui/plot_widget.cpp` |
| `theme` | Professional engineering visual theme | `src/gui/theme.cpp` |

## CLI

`src/cli/main.cpp` — CLI11-based: `info`, `verify` (AV1–AV10), `validate`, `run` (with `--out`, `--plotly`, `--no-report`).

## Build

- `hsa_core` static library: all non-Qt sources.
- `hsa-uq-cli`: links `hsa_core`.
- `hsa-uq-desktop` (Qt 6 Widgets + Svg): links `hsa_core` + Qt.
- `hsa-uq-tests` (GoogleTest): links `hsa_core` + GTest.

## Dependency direction (enforced)

- Domain → Infrastructure only (standard library + nlohmann/json).
- Application → Domain + Infrastructure.
- GUI/CLI → Application + Domain + Infrastructure (+ Qt for GUI).
- Tests → Domain + Infrastructure (no GUI).

No inheritance hierarchies are created for appearance; composition is preferred. No god objects.
