# HSA-UQ FEA Process Monitoring

## Refined desktop workflow

The FEA page starts the refined Python workflow asynchronously using Qt
`QProcess`. It runs Python with `-u` and `PYTHONUNBUFFERED=1`, and reads
stdout/stderr separately as data becomes available. The UI shows indeterminate
progress while the workflow runs and updates its status from the final exit
state or a process error.

The Python process orchestrates Gmsh, CalculiX, post-processing, CSV/config
generation, and the CLI `AssessmentService` call. Streaming the workflow
process keeps the Qt event loop available; it is not a progress percentage for
the solver's internal iterations.

## Separate FEA execution service

`FEAExecutionService` remains a separate C++ service for solver and mesh
availability and other FEA-study operations. It uses platform process
execution and has its own timeout behavior. The desktop refined workflow does
not call that blocking solver path; it runs the Python pipeline as a monitored
`QProcess`.

The normal in-process GUI **Run Assessment** action also remains separate: it
calls `ProjectModel::run` and invokes `AssessmentService` synchronously.

## UI behavior and limits

| UI element | Behavior |
|---|---|
| Solver/mesher status | Reports whether CalculiX, Gmsh, Python, the CLI, and workflow script are available |
| Run button | Starts the selected refined fillet/no-fillet workflow |
| Progress bar | Indeterminate while the external workflow is active |
| Log | Appends stdout and stderr as the process emits data |
| Completion state | Distinguishes normal zero exit from failure and enables the mesh action when the deck exists |
| Mesh viewer | Opens the generated C3D20R input deck as a Qt wireframe |

There is no user cancellation control or solver-percentage progress display.
The mesh viewer does not render stress contours. See
[FEA Architecture](FEA_ARCHITECTURE.md) and
[Known Limitations](KNOWN_LIMITATIONS.md).
