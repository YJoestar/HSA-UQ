# HSA-UQ — Developer Guide

Written for a second-year software engineering student who must understand and defend the software in front of a university jury. Explains architecture, OOP classes, responsibilities, data flow, error handling, configuration, algorithms, testing, GUI, FEA integration, reporting and reproducibility.

## 1. Architecture

`hsa_core` is one Qt-independent static-library target. It contains domain,
application, infrastructure, and reporting source areas and is linked by both
the CLI and desktop executable. The source areas have separate
responsibilities; they are not separately deployed services. See the
[architecture overview](ARCHITECTURE.md) and its
[source-linked diagram inventory](architecture/INVENTORY.md).

## 2. OOP classes and responsibilities

### Domain layer

| Class | Responsibility |
|-------|----------------|
| `Error` / `ErrorCode` | Error taxonomy: Schema, Configuration, UnsupportedJoint, InputData, Numerical, Internal |
| `Result<T, Error>` | C++20 value-or-error (replaces `std::expected`, which is C++23) |
| `StressSample`, `StressHistory` | Time-ordered stress samples at one reference location |
| `ReferencePoint` | x/t ratio plus stress at a reference location |
| `ExtrapolationWeights` | Exact computational weights; separate rounded display values |
| `ExtrapolationStrategy` (abstract) | Extrapolation interface |
| `LinearExtrapolation` | IIW linear: 5/3, −2/3 at 0.4t, 1.0t |
| `QuadraticExtrapolation` | IIW quadratic: 63/25, −56/25, 18/25 at 0.4t, 0.9t, 1.4t |
| `RainflowCounter` | Documented four-point rainflow counting; full cycle = 1.0, half-cycle = 0.5 |
| `CycleHistogram`, `CycleRecord`, `CycleBin` | Counted cycles and bins |
| `SNParameters`, `SNCurve`, `SNLife` | IIW FAT S-N curve; CA/VA branches; knee ΔσD; cut-off ΔσL |
| `ThicknessCorrection` | σ·(tref/t)^nt, applied only when t > tref |
| `MinerDamageCalculator`, `DamageResult` | Palmgren–Miner D = Σ n/N; per-bin contributions; criticality flag |
| `RobustnessStudy`, `RobustnessResult` | Reference-distance nominal / corners / samples; containment |
| `MeshStudyAnalyzer`, `GCIAnalysis` | Mesh sensitivity; GCI gated on monotonicity |

### Application layer

| Class | Responsibility |
|-------|----------------|
| `AssessmentConfiguration` | Full validated configuration |
| `AssessmentResult` | Complete result with methods, comparison, robustness, hashes, audits |
| `AssessmentService` / `executeAssessmentFile` | Orchestrate load → validate → pipeline → report |
| `Repositories` | Dataset / configuration persistence |

### Infrastructure layer

| Class | Responsibility |
|-------|----------------|
| `configuration_json` | Load/validate JSON config |
| `csv_io` | Strict CSV reader |
| `sha256` | SHA-256 checksums |
| `audit` | Deterministic + volatile audit records |
| `serialization` | JSON serialization |
| `report` | Offline HTML scientific report |

### Presentation layer

| Class | Responsibility |
|-------|----------------|
| `main_window` | Main window, navigation, stacked pages |
| `pages` | Assessment workflow pages |
| `widgets` | Reusable GUI widgets |
| `project_model` | In-memory project state |
| `plot_widget` | Offline HTML chart display |
| `theme` | Engineering visual theme |

### CLI

`src/cli/main.cpp` — CLI11: `info`, `verify` (AV1–AV10), `validate`, `run`.

## 3. Build and dependency boundaries

- `hsa-uq-cli` and `hsa-uq-desktop` both link the `hsa_core` static library.
- The desktop target additionally links Qt 6; the CLI and domain calculations
  do not depend on Qt.
- Application code orchestrates assessment and uses the domain and
  infrastructure facilities.
- Unit tests link `hsa_core`; UI acceptance tests launch the desktop executable.
- These are source and target boundaries, not independently deployed services.
  CMake does not create separate targets for the internal `hsa_core` source
  areas.

No inheritance hierarchies for appearance; composition preferred; no god objects.

## 4. Data flow (one assessment)

1. CLI/GUI loads JSON configuration (`configuration_json`).
2. CSV dataset is read and validated (`csv_io`): monotonic timestamps, no NaN/infinity, required columns present.
3. Configuration is validated against the schema (hot-spot type "a", reference distances match method, S-N invariants).
4. Extrapolation weights computed from exact rationals; validated to sum to 1.
5. Extrapolation applied to every time sample → hot-spot history.
6. Thickness correction applied (t > tref only).
7. Rainflow counting on corrected history.
8. S-N evaluation (CA or VA); Palmgren–Miner damage.
9. Optional robustness study over reference distances.
10. Report generated (HTML + JSON + audits); SHA-256 checksums of dataset and config recorded.

## 5. Error handling

Six error codes propagate through `Result<T, Error>`. Fatal errors produce no partial output. Non-fatal warnings are recorded in the audit log. The domain layer does not use exceptions for control flow.

## 6. Configuration

Versioned JSON schema (version "1.0"). The software rejects invalid inputs: missing fields, invalid schema versions, unsupported hot-spot type, missing CSV columns, non-numeric values, NaN/infinity, invalid thickness, non-monotonic/duplicate timestamps, invalid S-N parameters, invalid CA/VA convention. Extrapolation weights are computed, not trusted as arbitrary input.

## 7. Numerical precision

- Exact rational extrapolation coefficients (not rounded display values).
- Weights sum to 1 validated within 1e-12.
- Deterministic algorithms; stable serialization with `nlohmann::ordered_json`.
- Cross-platform byte-identical determinism not guaranteed (floating-point).

## 8. Testing strategy

- GoogleTest; 52 tests, 12 suites, all passing.
- Tests do not depend on the GUI.
- Mandatory analytical verifications AV1–AV10 implemented.
- Run: `ctest --test-dir build/<config> --output-on-failure` or `build/<config>/bin/hsa-uq-tests.exe`.

## 9. GUI architecture

Qt 6 Widgets + Svg. No Qt Charts; no Qt Graphs. Charts generated as offline Plotly.js HTML. Main window uses a navigation list + stacked widget. GUI classes are separate from engineering calculations.

## 10. FEA integration

HSA-UQ does not implement a general-purpose FEA solver; Gmsh and CalculiX are
external tools. The refined Python workflow meshes and solves two weld
geometry variants, recovers stress histories, generates fatigue CSV/config
files, and invokes the C++ CLI `AssessmentService`. Both cases completed in
the documented Windows validation environment; the generated loading history
is synthetic proportional scaling of one static FEA solution.

The desktop FEA page runs this workflow in an asynchronous `QProcess` and
streams stdout/stderr without blocking the GUI event loop. Its built-in Qt
viewer displays the generated C3D20R mesh as a rotatable wireframe; it does not
display stress contours. The normal in-process GUI assessment still calls
`ProjectModel::run` and `AssessmentService` synchronously. The two refined
geometry variants are not a mesh-convergence study, and the complete twelve-run
matrix remains pending. See [the recorded workflow](FEA_REFINED_WORKFLOW.md)
and [known limitations](KNOWN_LIMITATIONS.md).

## 11. Reporting

`ReportGenerator::generate` produces a standalone offline HTML report (Plotly.js vendored locally, no CDN), results JSON, configuration JSON, deterministic and volatile audit JSON. Print-friendly CSS enables browser print-to-PDF. Reports are generated from actual assessment data.

## 12. Reproducibility

See `docs/REPRODUCIBILITY.md`. Same inputs + same toolchain → bit-identical output. SHA-256 dataset and config checksums recorded.

## 13. Building and running

See `README.md` Build and Run sections.
