# Architecture Diagram Inventory

This is the supplemental named-atlas inventory. The portfolio-facing numbered
catalog `01`–`20`, with companion architecture notes, is
[`README.md`](README.md). Both sets are generated from source evidence; the
numbered family is the recommended entry point.

This named atlas is generated from
[`source/generate_architecture_atlas.py`](source/generate_architecture_atlas.py).
Each entry links the committed SVG to the primary source evidence used to draw
it. Diagrams describe current software structure and observed workflow paths;
they are not evidence of experimental fatigue validation.

| Diagram | Scope | Primary source evidence |
|---|---|---|
| [System context](../assets/architecture/system-context.svg) | Users, desktop/CLI, local engineering files, external FEA tools, and outputs | [`CMakeLists.txt`](../../CMakeLists.txt), [`pages.cpp`](../../src/gui/pages.cpp), [`main.cpp`](../../src/cli/main.cpp), [`pipeline.py`](../../fea/pipeline.py) |
| [Application containers](../assets/architecture/application-containers.svg) | Build targets and runtime-process boundaries | [`CMakeLists.txt`](../../CMakeLists.txt), [`pages.cpp`](../../src/gui/pages.cpp), [`pipeline.py`](../../fea/pipeline.py) |
| [Dependency layers](../assets/architecture/dependency-layers.svg) | Source-area roles and build-target composition; not separate runtime services | [`CMakeLists.txt`](../../CMakeLists.txt), [`assessment_service.cpp`](../../src/application/assessment_service.cpp) |
| [Domain subsystems](../assets/architecture/domain-subsystems.svg) | Fatigue, robustness, mesh-study, and FEA domain concepts | [`include/hsa/`](../../include/hsa/) |
| [Assessment components](../assets/architecture/assessment-components.svg) | Assessment orchestration and its collaborators | [`assessment_service.cpp`](../../src/application/assessment_service.cpp), [`pipeline.cpp`](../../src/domain/pipeline.cpp), [`repositories.cpp`](../../src/application/repositories.cpp) |
| [Input validation sequence](../assets/architecture/input-validation-sequence.svg) | Configuration and stress-history loading/validation | [`configuration_json.cpp`](../../src/infrastructure/configuration_json.cpp), [`csv_io.cpp`](../../src/infrastructure/csv_io.cpp), [`assessment_service.cpp`](../../src/application/assessment_service.cpp) |
| [CLI assessment sequence](../assets/architecture/cli-assessment-sequence.svg) | File-based `run` path into the application service | [`main.cpp`](../../src/cli/main.cpp), [`assessment_service.cpp`](../../src/application/assessment_service.cpp) |
| [GUI assessment sequence](../assets/architecture/gui-assessment-sequence.svg) | Standard in-process GUI assessment; this path is synchronous | [`pages.cpp`](../../src/gui/pages.cpp), [`project_model.cpp`](../../src/gui/project_model.cpp), [`assessment_service.cpp`](../../src/application/assessment_service.cpp) |
| [FEA process sequence](../assets/architecture/fea-process-sequence.svg) | Asynchronous refined workflow from GUI process launch through fatigue assessment | [`pages.cpp`](../../src/gui/pages.cpp), [`pipeline.py`](../../fea/pipeline.py), [`postprocess.py`](../../fea/postprocess.py), [`connect_to_fatigue.py`](../../fea/connect_to_fatigue.py), [`main.cpp`](../../src/cli/main.cpp) |
| [Data lineage](../assets/architecture/data-lineage.svg) | Input provenance, transformations, and generated outputs | [`assessment.json`](../../examples/demo/assessment.json), [`demo_stress_history.csv`](../../datasets/synthetic/demo_stress_history.csv), [`configuration_json.cpp`](../../src/infrastructure/configuration_json.cpp), [`audit.cpp`](../../src/infrastructure/audit.cpp), [`report.cpp`](../../src/reporting/report.cpp) |
| [Assessment object model](../assets/architecture/assessment-object-model.svg) | Configuration, assessment, method, pipeline, and robustness result types | [`assessment.hpp`](../../include/hsa/assessment.hpp), [`configuration.hpp`](../../include/hsa/configuration.hpp), [`pipeline.hpp`](../../include/hsa/pipeline.hpp), [`robustness.hpp`](../../include/hsa/robustness.hpp) |
| [Fatigue domain class model](../assets/architecture/fatigue-domain-class-model.svg) | Extrapolation strategies, cycle histograms, S-N evaluation, and damage | [`extrapolation.hpp`](../../include/hsa/extrapolation.hpp), [`rainflow.hpp`](../../include/hsa/rainflow.hpp), [`sn_curve.hpp`](../../include/hsa/sn_curve.hpp), [`damage.hpp`](../../include/hsa/damage.hpp) |
| [FEA UI class model](../assets/architecture/fea-ui-class-model.svg) | FEA page, monitored process, mesh viewer, and external workflow | [`pages.hpp`](../../src/gui/pages.hpp), [`pages.cpp`](../../src/gui/pages.cpp), [`mesh_viewer.hpp`](../../src/gui/mesh_viewer.hpp), [`mesh_viewer.cpp`](../../src/gui/mesh_viewer.cpp) |
| [Reporting and audit flow](../assets/architecture/reporting-audit-flow.svg) | HTML, serialized results, CSV outputs, and deterministic/volatile audit artifacts | [`report.cpp`](../../src/reporting/report.cpp), [`serialization.cpp`](../../src/infrastructure/serialization.cpp), [`audit.cpp`](../../src/infrastructure/audit.cpp) |
| [Result/error contract](../assets/architecture/result-error-contract.svg) | `Result<T, Error>` outcomes and assessment failure propagation | [`result.hpp`](../../include/hsa/result.hpp), [`error.hpp`](../../include/hsa/error.hpp), [`assessment_service.cpp`](../../src/application/assessment_service.cpp) |
| [FEA process state](../assets/architecture/fea-process-state.svg) | `QProcess` ready/running/completed/failed UI lifecycle, separate from `FEARun.status` | [`pages.cpp`](../../src/gui/pages.cpp), [`fea.hpp`](../../include/hsa/fea.hpp) |
| [Quality and test map](../assets/architecture/quality-test-map.svg) | CTest discovery and separately registered unit, UI, and QA entries | [`CMakeLists.txt`](../../CMakeLists.txt), [`tests/`](../../tests/), [`qa/`](../../qa/) |

## Interpretation notes

- `hsa_core` is one static-library target. Its domain, application,
  infrastructure, and reporting directories are source areas, not separate
  deployed services.
- The normal GUI assessment calls `AssessmentService` synchronously in-process.
  The refined FEA-to-fatigue workflow is a distinct asynchronous `QProcess`
  workflow that eventually invokes the CLI.
- Gmsh and CalculiX are external executables. The mesh viewer is a Qt wireframe
  viewer and does not render stress contours.
- The refined FEA comparison uses two geometry variants with synthetic
  proportional load histories; it is not the complete twelve-run matrix or a
  mesh-convergence/experimental validation result.

See [Diagram Conventions](DIAGRAM_CONVENTIONS.md) and
[Architecture](../ARCHITECTURE.md).
