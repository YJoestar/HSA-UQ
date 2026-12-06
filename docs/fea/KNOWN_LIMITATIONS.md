# HSA-UQ FEA Known Limitations

This page records the current FEA-specific limits. For executed refined cases
and measured assessment results, see the
[workflow report](FINAL_REPORT.md) and
[refined FEA workflow details](../FEA_REFINED_WORKFLOW.md).

## Solver and mesh

- The documented refined fillet and no-fillet cases completed with Gmsh 4.15.2
  and CalculiX `ccx_i8` 2.23. The meshes use 0.5 mm local sizing near the weld
  toe/reference points and 1.0 mm sizing in the far field.
- The complete twelve-run experiment is still incomplete. The two refined
  geometry variants are not a mesh-convergence sequence and do not establish
  mesh convergence.
- The Windows `ccx.exe` PaStiX backend has compatibility issues with quadratic
  elements in the documented environment; `ccx_i8` was used for the validated
  refined runs.
- The model has one element layer through the plate thickness, limiting
  through-thickness stress resolution.

## Stress recovery and loading

- Reference-point stress is recovered from displacement gradients
  (`σxx = E·dux/dx`) because the configured `.frd` stress output is not usable
  in this workflow. The recovery is sensitive to nodal spacing and is not an
  independent validation of local stress accuracy.
- Each fatigue CSV contains 570 samples formed by proportionally scaling one
  static FEA solution. This is synthetic demonstration loading, not measured
  or thesis-prescribed variable-amplitude loading.
- No experimental fatigue-life validation is claimed.

## Desktop visualization and execution

- The refined workflow runs asynchronously in `QProcess` and streams stdout
  and stderr without blocking the GUI event loop.
- The built-in Qt viewer renders the generated C3D20R mesh as a rotatable
  wireframe. It does not use VTK and does not display stress or displacement
  contours.
- The normal in-process GUI assessment still runs synchronously. The
  asynchronous monitor applies to the separate refined FEA-to-fatigue
  workflow.
- The refined workflow does not provide a user cancellation control.

## Related documentation

- [Refined workflow report](FINAL_REPORT.md)
- [Environment audit](ENVIRONMENT_AUDIT.md)
- [Architecture overview](../ARCHITECTURE.md)
- [Root known limitations](../KNOWN_LIMITATIONS.md)
