# Runtime Flows

The runtime views show observed call paths and process handoffs. They are not
timing diagrams, and they do not imply that every page participates in every
run.

![Runtime paths](../assets/architecture/17-runtime-sequences.svg)

## CLI assessment path

1. `hsa-uq-cli` parses arguments with CLI11 and dispatches `run`.
2. The command loads the assessment JSON and stress-history CSV through the
   repository ports, checking schema/configuration validity, finite values, and
   time ordering.
3. Input SHA-256 hashes are computed.
4. `AssessmentService::run()` selects the configured extrapolation methods,
   calls `runPipeline()` for each, runs enabled robustness studies, and builds
   `AssessmentResult`.
5. The CLI prints a summary and writes requested artifacts. Report generation
   is skipped when `--no-report` is used; the fatigue result remains available.

The file/process boundary is shown in
[08-io-architecture](../assets/architecture/08-io-architecture.svg).

## Desktop standard assessment

The normal **Run Assessment** action calls `ProjectModel::run()`, which invokes
`AssessmentService` synchronously in-process. Pages share the same
`ProjectModel`; the results page reads the resulting state. This path does not
use an external process.

![Desktop structure](../assets/architecture/10-desktop-architecture.svg)

## Refined FEA-to-fatigue path

This is a separate asynchronous workflow:

1. `FEAPage` starts `QProcess` with `python -u pipeline.py refined ...` and
   unbuffered output.
2. `pipeline.py` runs Gmsh to create the 2D surface mesh, extrudes it into
   C3D20R elements, writes the CalculiX deck, and runs CalculiX.
3. `postprocess.py` / `extract_stress.py` recover reference stresses from the
   `.frd` result.
4. `connect_to_fatigue.py` writes the generated CSV and configuration and calls
   the HSA-UQ CLI with `--no-report`.
5. The GUI consumes stdout/stderr while the Qt event loop remains available,
   then handles completion or failure. `MeshViewerDialog` can read the generated
   `model.inp` and display a wireframe; it does not show stress contours.

The workflow is shown in
[12-fea-integration-architecture](../assets/architecture/12-fea-integration-architecture.svg).
The generated fatigue history is a synthetic proportional scaling of one static
solution, not measured loading.

## Data lifecycle

Both input routes converge on the same C++ fatigue assessment:

- The file-based route starts with assessment JSON plus a CSV of reference
  stresses or a sampled history.
- The FEA route starts with a solver deck/result, recovers reference stresses,
  and generates a CSV/configuration for the CLI.
- Both produce an `AssessmentResult`; serialization and reporting then write
  JSON, CSV, audit, and offline HTML artifacts.

![Assessment and FEA data lineage](../assets/architecture/20-data-lifecycle.svg)

## Sensitivity paths

Reference-distance robustness is executed inside the assessment orchestration:
for each enabled distance interval, the study builds sample ratio combinations
and reruns the full pipeline. The stored result includes sampled range/damage
bounds, containment flags, and warnings. It is a deterministic sensitivity
sweep, not a probabilistic uncertainty analysis.

Mesh-study analysis is a separate path: supplied `MeshStudyData` is compared by
`MeshStudyAnalyzer`, and GCI is reported only when its gates are satisfied. The
current repository evidence contains two geometry variants, so this path is not
presented as a convergence result.

## Reporting and audit path

Results are serialized to JSON and CSV, and audit records are split into
deterministic calculation records and volatile records such as timestamps or
environment values. The HTML report is self-contained and uses the vendored
Plotly license/bundle. Report generation consumes results; it does not change
the numerical result.

See [18-reporting-audit](../assets/architecture/18-reporting-audit.svg) and the
[scientific plots](../visualization/SCIENTIFIC_PLOTS.md) for result
visualization.
