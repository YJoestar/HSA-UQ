# HSA-UQ — FEA Visualization Report

## FEA Integration Status

| Component | Status | Details |
|-----------|--------|---------|
| CalculiX discovery | PARTIAL | ccx_i8.exe found and functional |
| Gmsx discovery | PARTIAL | gmsh.exe found |
| Input deck generation | PASS | Geometry, mesh, loading decks generated |
| Solver invocation | PARTIAL | ccx_i8.exe executes successfully |
| Solver exit codes | PARTIAL | Exit code 0 for successful runs |
| Output file parsing | PASS | .frd nodal stress extraction |
| Stress extraction | PASS | Nodal stress tensor extraction |
| Coordinate transformation | PASS | σn = nᵀσn implemented |
| Stress sampling locations | PASS | 0.4t, 0.9t, 1.0t, 1.4t |
| CSV export | PASS | Result CSV export |

## Twelve-Run Experiment Status

| Run | Mesh | Weld | Method | Distance | Status |
|-----|------|------|--------|----------|--------|
| 1 | Coarse | With fillet | Linear | Nominal | COMPLETED |
| 2 | Coarse | Without fillet | Linear | Nominal | COMPLETED |
| 3 | Medium | With fillet | Linear | Nominal | PENDING |
| 4 | Medium | Without fillet | Linear | Nominal | PENDING |
| 5 | Refined | With fillet | Linear | Nominal | PENDING |
| 6 | Refined | Without fillet | Linear | Nominal | PENDING |
| 7 | Medium | With fillet | Quadratic | Nominal | PENDING |
| 8 | Medium | Without fillet | Quadratic | Nominal | PENDING |
| 9 | Medium | With fillet | Linear | Lower | PENDING |
| 10 | Medium | With fillet | Linear | Upper | PENDING |
| 11 | Medium | With fillet | Quadratic | Lower | PENDING |
| 12 | Medium | With fillet | Quadratic | Upper | PENDING |

## Data Integrity

- Input/output SHA-256 hashes recorded for all FEA inputs and outputs
- Solver version detection implemented
- Result provenance tracked (synthetic vs FEA-derived)
- No FEA results presented as synthetic or vice versa

## Limitations

CalculiX Windows executable (ccx.exe) crashes on C3D20 element decks. ccx_i8.exe works correctly. Twelve-run experiment cannot be fully executed on current hardware due to compute time requirements for medium/refined meshes.
