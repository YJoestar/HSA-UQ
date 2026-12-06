# Architecture Atlas

This directory documents the implemented HSA-UQ software boundary with
source-grounded diagrams. The numbered family `01`–`20` is the portfolio-facing
catalog; the earlier named SVG atlas remains available as supplemental material.
Diagrams describe code organization, call paths, process handoffs, and data
artifacts. They are not experimental fatigue evidence.

## Numbered catalog

All files are under [`docs/assets/architecture/`](../assets/architecture/).
Each SVG contains an accessible title and description. The editable source is
[`source/generate_documentation_atlas.py`](source/generate_documentation_atlas.py),
which reuses the builders in
[`source/generate_architecture_atlas.py`](source/generate_architecture_atlas.py)
for the aliased views.

| # | Diagram | Question it answers | Primary evidence |
|---|---|---|---|
| 01 | [System context](../assets/architecture/01-system-context.svg) | Who and what surrounds HSA-UQ? | `CMakeLists.txt`, `src/gui/pages.cpp`, `src/cli/main.cpp`, `fea/pipeline.py` |
| 02 | [Application containers](../assets/architecture/02-application-containers.svg) | What is a build target and what is a runtime process? | `CMakeLists.txt`, `src/gui/pages.cpp`, `fea/pipeline.py` |
| 03 | [Dependency layers](../assets/architecture/03-dependency-layers.svg) | How do source areas depend on each other inside `hsa_core`? | `CMakeLists.txt`, `src/application/assessment_service.cpp` |
| 04 | [Domain subsystems](../assets/architecture/04-domain-subsystems.svg) | Which numerical operations form the domain pipeline? | `include/hsa/`, `src/domain/` |
| 05 | [Stress processing](../assets/architecture/05-stress-processing.svg) | How does a sampled dataset become a corrected hot-spot history? | `pipeline.cpp`, `stress_history.cpp`, `extrapolation.cpp`, `thickness.cpp` |
| 06 | [Fatigue engine](../assets/architecture/06-fatigue-engine.svg) | How does a corrected history become cycles, lives, and damage? | `rainflow.cpp`, `sn_curve.cpp`, `damage.cpp` |
| 07 | [Sensitivity architecture](../assets/architecture/07-sensitivity-architecture.svg) | How are reference-distance and mesh-study sensitivity separated? | `robustness.hpp/.cpp`, `mesh_study.hpp/.cpp` |
| 08 | [I/O architecture](../assets/architecture/08-io-architecture.svg) | Where is the file/process boundary and how are errors returned? | `repositories.hpp`, `configuration_json.cpp`, `csv_io.cpp`, `serialization.hpp`, `audit.hpp`, `report.cpp` |
| 09 | [Assessment components](../assets/architecture/09-assessment-components.svg) | Which application services and data ports run an assessment? | `assessment_service.cpp`, `pipeline.cpp`, `repositories.cpp` |
| 10 | [Desktop architecture](../assets/architecture/10-desktop-architecture.svg) | How do Qt pages, `ProjectModel`, and `QProcess` relate? | `main_window.cpp`, `project_model.cpp`, `pages.hpp/.cpp`, `mesh_viewer.cpp` |
| 11 | [CLI architecture](../assets/architecture/11-cli-architecture.svg) | How does CLI11 dispatch to validation, assessment, and FEA commands? | `src/cli/main.cpp`, `CMakeLists.txt` |
| 12 | [FEA integration](../assets/architecture/12-fea-integration-architecture.svg) | Which process launches Gmsh, CalculiX, Python, and the CLI? | `src/gui/pages.cpp`, `fea/pipeline.py`, `postprocess.py`, `connect_to_fatigue.py` |
| 13 | [Domain object model](../assets/architecture/13-domain-class-model.svg) | Which source-backed classes and result types form the domain? | `include/hsa/*.hpp` |
| 14 | [Stress class model](../assets/architecture/14-stress-class-model.svg) | How are datasets, strategies, weights, and corrections modeled? | `stress_history.hpp`, `extrapolation.hpp`, `thickness.hpp` |
| 15 | [Assessment class model](../assets/architecture/15-assessment-class-model.svg) | How does an assessment retain methods and robustness evidence? | `assessment.hpp`, `configuration.hpp`, `pipeline.hpp`, `robustness.hpp` |
| 16 | [Sensitivity class model](../assets/architecture/16-sensitivity-class-model.svg) | Which types represent robustness and mesh-study evidence? | `robustness.hpp`, `mesh_study.hpp` |
| 17 | [Runtime sequences](../assets/architecture/17-runtime-sequences.svg) | What are the observed CLI, desktop, and FEA call paths? | `src/cli/main.cpp`, `src/gui/pages.cpp`, `project_model.cpp`, `fea/pipeline.py` |
| 18 | [Reporting and audit](../assets/architecture/18-reporting-audit.svg) | Which artifacts are deterministic and which are volatile? | `report.cpp`, `serialization.cpp`, `audit.cpp` |
| 19 | [Testing and QA](../assets/architecture/19-testing-qa.svg) | How are unit, UI, and numerical QA entries registered? | `CMakeLists.txt`, `tests/`, `qa/` |
| 20 | [Data lifecycle](../assets/architecture/20-data-lifecycle.svg) | How do the file-based and FEA input routes converge? | `assessment.json`, `demo_stress_history.csv`, `configuration_json.cpp`, `audit.cpp`, `report.cpp` |

## Companion notes

- [Overview](OVERVIEW.md) — purpose, boundary, actors, and claim discipline.
- [Subsystems](SUBSYSTEMS.md) — responsibilities of each source area.
- [Object model](OBJECT_MODEL.md) — key structs, classes, and return types.
- [Runtime flows](RUNTIME_FLOWS.md) — CLI, desktop, FEA, robustness, and report paths.
- [Named atlas inventory](INVENTORY.md) — supplemental named diagrams and evidence.
- [Diagram conventions](DIAGRAM_CONVENTIONS.md) — arrows, colors, and UML notation.

## Real versus illustrative

The diagrams are **source-grounded illustrations**, not runtime traces:

- Boxes correspond to real files, classes, build targets, pages, or process
  stages. Edges follow implemented calls, dependencies, or observed handoffs.
- Arrows are not timing measurements and do not imply one global ownership
  graph. Class diagrams are selected views, not complete API listings.
- The refined FEA view records an implemented workflow; its 570-sample fatigue
  history is a synthetic proportional scaling of one static solution. It is not
  measured loading or experimental validation.
- The mesh-study diagram documents an implemented analysis path. The repository
  currently contains two refined geometry variants, not a verified convergence
  sequence, so no mesh-sensitivity curve is claimed.

## Regenerate

From the repository root:

```powershell
python docs/architecture/source/generate_documentation_atlas.py
```

The generator writes all 20 numbered SVGs to `docs/assets/architecture/`.
Pass `--preview-dir <path>` to additionally write PNG previews for review.
It requires matplotlib, which is a documentation-only dependency and is not
linked into the C++ applications.
