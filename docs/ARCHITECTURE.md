# HSA-UQ Architecture

## Overview

HSA-UQ builds one C++ static library, `hsa_core`, containing domain,
application, infrastructure, and reporting sources. The CLI and Qt desktop
application link that library; these source areas are not separate runtime
services. Gmsh and CalculiX are external programs used by the Python FEA
workflow.

![HSA-UQ application and process boundaries](assets/architecture/02-application-containers.svg)

The [source-linked architecture atlas](architecture/README.md) contains the
numbered `01`–`20` catalog plus companion notes on the overview, subsystems,
object model, and runtime flows. The older named atlas remains available as
supplemental material in the [inventory](architecture/INVENTORY.md); its
[conventions](architecture/DIAGRAM_CONVENTIONS.md) distinguish build-time
dependencies, synchronous calls, and runtime process/data handoffs.

![Compile-time dependency layers](assets/architecture/03-dependency-layers.svg)

## Build targets

| Target | Role | Source |
|---|---|---|
| `hsa_core` | Qt-independent static library shared by desktop and CLI | `src/domain/`, `src/application/`, `src/infrastructure/`, `src/reporting/` |
| `hsa-uq-cli` | Command-line assessment and study entry point | `src/cli/main.cpp` |
| `hsa-uq-desktop` | Qt 6 Widgets application | `src/gui/` |
| Test and QA targets | Unit, UI acceptance, and separately registered QA tests | `tests/`, `qa/`, `CMakeLists.txt` |

`hsa_core` composition is defined in [`CMakeLists.txt`](../CMakeLists.txt).
Its source areas have distinct responsibilities, but CMake compiles them into
one library.

## Assessment paths

![Runtime paths](assets/architecture/17-runtime-sequences.svg)

### CLI

`hsa-uq-cli run` loads and validates the configuration and CSV, runs
`AssessmentService`, and writes result and report artifacts. The CLI can
disable report generation for workflows that only need the fatigue result.

### Standard in-process GUI assessment

The normal **Run Assessment** action calls `ProjectModel::run`, which invokes
`AssessmentService` directly. This path is synchronous; the GUI's refined FEA
process monitor does not change this behavior.

### Refined FEA-to-fatigue workflow

![Refined FEA-to-fatigue integration](assets/architecture/12-fea-integration-architecture.svg)

From the FEA page, the desktop starts Python with `QProcess`, `-u`, and
`PYTHONUNBUFFERED=1`. Separate stdout and stderr handlers append process output
while the Qt event loop remains available. The process runs the refined
workflow: Gmsh creates the 2D mesh; Python extrudes it into C3D20R elements;
CalculiX solves the model; post-processing creates stress histories and the
fatigue CSV/configuration; then the HSA-UQ CLI invokes `AssessmentService`.
The GUI observes completion, exit status, and process errors.

The built-in mesh viewer parses the generated CalculiX input deck and draws a
rotatable C3D20R wireframe using Qt painting. It does not use VTK and does not
display stress contours.

## Source areas

| Area | Responsibility |
|---|---|
| `src/domain/` | Extrapolation, rainflow, S-N evaluation, thickness correction, damage, robustness, and mesh-study analysis |
| `src/application/` | Assessment orchestration, demo workflows, and repositories |
| `src/infrastructure/` | Configuration/CSV I/O, FEA execution, serialization, audit, and hashing |
| `src/reporting/` | Offline HTML report generation |
| `src/cli/` | CLI command handlers |
| `src/gui/` | Qt pages, project state, plots, themes, and mesh viewer |
| `fea/` | Gmsh/CalculiX workflow, mesh conversion, post-processing, and fatigue handoff |

## Evidence and limits

- Two refined geometry variants (fillet and no-fillet) completed through mesh,
  solve, stress recovery, generated CSV, and `AssessmentService`.
- Their 570-sample fatigue histories are synthetic proportional scalings of a
  single static FEA solution, not measured or thesis-prescribed load histories.
- The two geometry variants are not a mesh-convergence study. The full
  twelve-run matrix and experimental fatigue-life validation remain incomplete.
- The viewer is wireframe-only; it is not a VTK stress/contour viewer.

See [Refined FEA Workflow](FEA_REFINED_WORKFLOW.md),
[Known Limitations](KNOWN_LIMITATIONS.md), and the
[architecture diagram catalog](architecture/README.md) for details.
