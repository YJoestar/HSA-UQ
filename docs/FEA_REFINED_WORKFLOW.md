# Refined FEA-to-Fatigue Workflow

The refined mesh level uses local refinement instead of applying 0.5 mm
elements to the entire plate. The generator keeps 0.5 mm resolution around the
weld toe and reference points (x = 22–50 mm, y = 42–66 mm) and uses 1.0 mm
elements in the far field. Coarse and medium mesh settings are unchanged.
`python fea/pipeline.py refined with_fillet` (or `without_fillet`) now runs
meshing, CalculiX, stress post-processing, CSV/config generation, and the CLI
`AssessmentService` in one checked workflow. `--out` selects an isolated output
directory; otherwise a timestamped experiment directory is created. `--cli`
selects the HSA-UQ CLI executable.

## Desktop Workflow

On the FEA Integration page, choose the weld representation and select **Run
Refined FEA + Fatigue**. A Qt `QProcess` starts the Python workflow without
blocking the GUI and streams mesher, solver, post-processing, and assessment
output into the log. Each run is stored in the user's HSA-UQ application-data
directory. Once complete, **View 3D mesh** opens the generated CalculiX input
deck in the built-in, rotatable Qt wireframe viewer; this path does not depend
on VTK.

The geometry is extruded as a recombined hexahedral mesh. The C3D27-to-C3D20R
converter maps edge nodes from their geometric corner pairs and omits unused
face/body-center nodes; this avoids depending on Gmsh's element-format-specific
edge ordering and prevents disconnected nodes from entering the solver input.

## Validation on Windows

Validated with Gmsh 4.15.2 and CalculiX ccx_i8 2.23:

| Mesh | C3D27 hexahedra | CalculiX result |
|---|---:|---|
| Medium, no fillet | 11,593 | Existing comparison mesh |
| Refined, no fillet | 13,380 | Solver exit 0 |
| Refined, fillet | 14,190 | Solver exit 0 |

Both refined runs completed locally in the Windows validation environment,
produced usable CalculiX `.frd` output and reference-point stress histories,
and generated a 570-sample fatigue CSV. The final CLI invocation ran
`AssessmentService` on each generated CSV; the output below is from that
end-to-end run.

## AssessmentService Results

The generated configurations were run through the C++ CLI, which calls
`AssessmentService`:

| Case | Hot-spot range | Rainflow cycles | Miner damage |
|---|---:|---:|---:|
| Refined, fillet | 246.831 MPa | 114.5 | 0.000293886 |
| Refined, no fillet | 232.010 MPa | 114.5 | 0.000244061 |

These are deterministic demonstration results from proportional scaling of a
single static FEA solution; the load history is not measured or
thesis-prescribed experimental data.
