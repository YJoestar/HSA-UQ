# HSA-UQ FEA-to-Fatigue Workflow Status

## Summary

The refined FEA-to-fatigue workflow has been executed end to end for two weld
geometry variants. Gmsh generated locally refined meshes, CalculiX solved them,
post-processing produced stress histories and fatigue inputs, and the HSA-UQ
CLI ran `AssessmentService` on each generated CSV.

This completes the refined workflow capability, not the full twelve-run
research matrix, a mesh-convergence study, or experimental fatigue-life
validation.

## Executed refined cases

The meshes use 0.5 mm sizing near the weld toe/reference points and 1.0 mm in
the far field. Solver and assessment evidence is recorded in
[`FEA_REFINED_WORKFLOW.md`](../FEA_REFINED_WORKFLOW.md).

| Geometry | C3D20R elements | Hot-spot range | Rainflow cycles | Miner damage |
|---|---:|---:|---:|---:|
| Weld fillet | 14,190 | 246.831 MPa | 114.5 | 0.000293886 |
| No fillet | 13,380 | 232.010 MPa | 114.5 | 0.000244061 |

Both runs used Gmsh 4.15.2 and CalculiX `ccx_i8` 2.23 and completed with
solver output. Their 570-sample fatigue histories are synthetic proportional
scalings of one static FEA solution; they are not measured or
thesis-prescribed loading.

## Executed workflow

1. Gmsh generates a 2D quadrilateral surface mesh.
2. Python extrudes the surface and writes a shared-node C3D20R CalculiX deck.
3. CalculiX solves the model and writes displacement results.
4. `fea/postprocess.py` recovers reference-point stresses from displacement
   gradients and generates stress-history data.
5. `fea/connect_to_fatigue.py` writes the synthetic proportional-load CSV and
   schema-valid assessment configuration.
6. The HSA-UQ CLI runs the generated configuration through `AssessmentService`.

The stress recovery uses displacement gradients (`σxx = E·dux/dx`) because
the configured CalculiX stress output is not usable in this workflow. The
derived histories are a demonstration handoff, not independent validation of
the local stress field.

## Desktop workflow

The FEA page launches the refined Python workflow using asynchronous
`QProcess`, `-u`, and `PYTHONUNBUFFERED=1`. Separate stdout and stderr handlers
stream output to the UI; process completion and errors update the run status.
This keeps the GUI event loop available while the external workflow runs.

The built-in Qt mesh viewer parses the generated CalculiX deck and displays a
rotatable C3D20R wireframe. It does not depend on VTK and does not render
stress or displacement contours. The normal in-process GUI **Run Assessment**
path remains synchronous and is separate from the monitored FEA workflow.

## Remaining scope and limitations

- The complete twelve-run matrix remains incomplete. The two refined geometry
  variants alone do not establish mesh convergence.
- The generated load histories are synthetic; no experimental fatigue-life
  validation is claimed.
- Stress is recovered from displacement gradients rather than directly from
  the `.frd` stress field.
- The viewer is wireframe-only; stress contours and displacement contours are
  not implemented.
- `ccx_i8` was used for the documented runs. The Windows `ccx.exe` PaStiX
  backend has a separate compatibility issue with these quadratic elements.

See the [root validation report](../VALIDATION_REPORT.md),
[known limitations](../KNOWN_LIMITATIONS.md), and
[architecture atlas](../architecture/INVENTORY.md) for broader project
evidence.
