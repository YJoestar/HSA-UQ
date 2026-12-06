# Subsystems

HSA-UQ is compiled as one static library plus two applications. The source
areas below are logical responsibilities inside that library, not independently
deployed services. The domain area has no Qt dependency.

![Compile-time dependency layers](../assets/architecture/03-dependency-layers.svg)

## `src/domain/` — numerical engine

| Unit | Responsibility |
|---|---|
| `configuration.cpp` | Validates assessment configuration invariants and method/ratio combinations. |
| `stress_history.cpp` | Owns time/column data, provenance label, ratio lookup, sampling, and weighted sample accumulation. |
| `extrapolation.cpp` | Implements the strategy interface, exact rational weights, and weighted extrapolation results. |
| `thickness.cpp` | Applies the thickness factor only when the plate exceeds the reference thickness. |
| `rainflow.cpp` | Extracts reversals and counts cycles using `thesis_four_point` or `consecutive_half_cycles`. |
| `sn_curve.cpp` | Evaluates the configured CA/VA S-N branches, knee, and cut-off behavior. |
| `damage.cpp` | Computes per-bin and total Palmgren–Miner damage and criticality. |
| `pipeline.cpp` | Composes sampling, extrapolation, thickness correction, rainflow, S-N evaluation, and damage into `PipelineResult`. |
| `robustness.cpp` | Sweeps enabled reference-distance intervals and reruns the pipeline for each deterministic sample. |
| `mesh_study.cpp` | Compares supplied mesh levels, checks monotonicity, and gates apparent-order/GCI analysis. |
| `fea.cpp`, `verification.cpp`, `version.cpp` | FEA domain types, analytical verification checks, and version metadata. |

The numerical sequence is shown in
[stress processing](../assets/architecture/05-stress-processing.svg) and
[fatigue engine](../assets/architecture/06-fatigue-engine.svg); the domain map
is [04-domain-subsystems](../assets/architecture/04-domain-subsystems.svg).

## `src/application/` — orchestration

| Unit | Responsibility |
|---|---|
| `assessment_service.cpp` | Validates, selects methods, runs `runPipeline`, runs robustness studies, computes the linear/quadratic comparison, and assembles `AssessmentResult`. |
| `repositories.cpp` | Loads configuration and CSV data through the repository ports and returns `Result<T, Error>`. |
| `demo_runner.cpp` | Runs the bundled synthetic demonstration through the same assessment path. |

The application view is
[09-assessment-components](../assets/architecture/09-assessment-components.svg).

## `src/infrastructure/` — file and process adapters

| Unit | Responsibility |
|---|---|
| `configuration_json.cpp` | Parses and validates JSON configuration fields. |
| `csv_io.cpp` | Parses CSV headers/rows, checks finite values and time ordering, and constructs datasets. |
| `sha256.cpp` | Computes input hashes used in results and audit records. |
| `serialization.cpp` | Writes result JSON and history/cycle/damage CSV artifacts. |
| `audit.cpp` | Writes deterministic calculation records and volatile environment records. |
| `fea_execution_service.cpp` | Checks solver availability and supports FEA study execution from the CLI. |

The file/process boundary and error-return contract are shown in
[08-io-architecture](../assets/architecture/08-io-architecture.svg).

## `src/reporting/` — offline presentation

| Unit | Responsibility |
|---|---|
| `report.cpp` | Builds a self-contained HTML report with vendored Plotly.js. |
| `demo_report.cpp` | Supports the bundled demonstration report path. |

Reporting consumes results and provenance; it does not participate in the
numerical calculation. See
[18-reporting-audit](../assets/architecture/18-reporting-audit.svg).

## `src/cli/` — command boundary

`src/cli/main.cpp` defines the CLI11 application and dispatches `info`,
`verify`, `validate`, `run`, and `fea` commands. Assessment commands reuse the
same repositories and `AssessmentService` as the desktop application. Exit
codes distinguish argument errors, input/assessment errors, and success.

![CLI architecture](../assets/architecture/11-cli-architecture.svg)

## `src/gui/` — Qt desktop

| Area | Responsibility |
|---|---|
| `main_window.cpp` | Sidebar, stacked pages, menus, and theme integration. |
| `project_model.cpp` | Shared draft configuration, dataset, result, and history state. |
| `pages.hpp/.cpp` | Setup, assessment, results, sensitivity, mesh study, benchmark, history, settings, demo, and FEA pages. |
| `plot_widget.cpp` | Result plotting widget. |
| `mesh_viewer.cpp` | Rotatable C3D20R wireframe viewer that reads a CalculiX input deck; no VTK and no stress contours. |
| `theme/` | Light/dark tokens, component styles, contrast validation, and UI acceptance support. |

The normal **Run Assessment** action is synchronous and in-process. Only the
refined FEA workflow uses `QProcess` and streams process output asynchronously.
See [10-desktop-architecture](../assets/architecture/10-desktop-architecture.svg).

## `fea/` — external workflow

`fea/pipeline.py` orchestrates Gmsh, CalculiX, post-processing, and the
fatigue handoff. `postprocess.py` and `extract_stress.py` recover reference
stresses; `connect_to_fatigue.py` creates the generated CSV/configuration and
invokes the CLI. Gmsh and CalculiX remain external executables.

![Refined FEA integration](../assets/architecture/12-fea-integration-architecture.svg)

## Sensitivity mechanisms

Two mechanisms are deliberately separate:

- **Reference-distance robustness** reruns the implemented pipeline over
  configured distance intervals. Results are deterministic sensitivity samples,
  not probabilities or rigorous interval propagation.
- **Mesh-study analysis** compares supplied mesh levels and computes GCI only
  when its monotonicity and refinement-ratio gates are satisfied. The bundled
  evidence contains two refined geometry variants, so it is not presented as a
  convergence study.

See [07-sensitivity-architecture](../assets/architecture/07-sensitivity-architecture.svg)
and [16-sensitivity-class-model](../assets/architecture/16-sensitivity-class-model.svg).

## Tests and QA

CTest registers unit, UI acceptance, and separately declared numerical QA
entries. Verification checks algorithm implementation; it is distinct from
experimental validation. See
[19-testing-qa](../assets/architecture/19-testing-qa.svg).
