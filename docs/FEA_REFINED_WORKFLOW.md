# Refined FEA-to-Fatigue Workflow

The refined mesh level now uses local refinement instead of applying 0.5 mm
elements to the entire plate. The generator keeps 0.5 mm resolution around the
weld toe and reference points (x = 22–50 mm, y = 42–66 mm) and uses 1.0 mm
elements in the far field. Coarse and medium mesh settings are unchanged.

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

Both refined runs produced CalculiX `.frd` output and reference-point stress
histories from the displacement-gradient postprocessor. The proportional
load-history generator then produced a 570-sample fatigue CSV for each case.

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
