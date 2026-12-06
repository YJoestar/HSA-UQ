# HSA-UQ FEA Environment Audit

Generated: 2026-12-05
Repository: D:\HCU CQ

## 1. Executable Detection

| Tool | Path | Version | Status |
|------|------|---------|--------|
| Gmsh | `D:\msys\ucrt64\bin\gmsh.exe` | 4.15.2 | Available |
| CalculiX (ccx) | `D:\msys\ucrt64\bin\ccx.exe` | 2.23 | Available (PaStiX backend) |
| CalculiX (ccx_i8) | `D:\msys\ucrt64\bin\ccx_i8.exe` | 2.23 i8 | Available (SPOOLES backend) |
| Python 3 | `D:\msys\ucrt64\bin\python3.exe` | 3.14.10 | Available |
| CMake | `cmake` | 4.5.1 | Available |
| g++ | `g++` | 16.2.0 (MSYS2) | Available |

## 2. Solver Backend Analysis

### ccx.exe (PaStiX backend)
- Architecture: Parallel sparse direct solver (PaStiX 6.4.0)
- Issue: Crashes with access violation (exit code 0xC0000005) on C3D8 linear hexahedral elements on Windows
- Issue: Fails with "nonpositive jacobian" on C3D20/C3D20R quadratic elements
- Conclusion: **Not usable for C3D20R on this Windows system**

### ccx_i8.exe (SPOOLES backend)
- Architecture: SPOOLES sparse direct solver (64-bit integers)
- Status: **Works correctly** with C3D8 and C3D20R elements
- Tested: Minimal C3D20R brick patch test - PASSED (exit code 0)
- Selected backend for HSA-UQ FEA integration

## 3. Smoke Test Results

### C3D8 linear brick (ccx_i8)
- Input: 8-node linear hexahedron, 10x10x10 mm, E=210000 MPa, nu=0.3
- Boundary: x=0 face encastre, x=10 face prescribed ux=0.0047619 (100 MPa strain)
- Result: **PASSED** - Job finished, exit code 0
- Output: .frd, .sta, .cvg, .dat generated

### C3D20R quadratic brick (ccx_i8)
- Input: 20-node quadratic hexahedron (Abaqus/CalculiX node ordering)
- Result: **PASSED** - Job finished, exit code 0
- Critical finding: C3D20/C3D20R node ordering must follow Abaqus convention:
  - Positions 1-8: corners (bottom face 1-4, top face 5-8)
  - Positions 9-12: bottom face edge midpoints (edges 1-2, 2-3, 3-4, 4-1)
  - Positions 13-16: top face edge midpoints (edges 5-6, 6-7, 7-8, 8-5)
  - Positions 17-20: VERTICAL edge midpoints (edges 1-5, 2-6, 3-7, 4-8)
    - 17: edge 1-5, 18: edge 2-6, 19: edge 3-7, 20: edge 4-8
- Swapping nodes 19/20 (edges 3-7 / 4-8) causes "nonpositive jacobian" errors

### Gmsh mesh generation
- Gmsh 4.15.2 generates 27-node quadratic hexahedra (C3D27) via `Mesh.ElementOrder = 2`
- Gmsh C3D27 positions 1-20 match CalculiX C3D20 ordering exactly
- Gmsh positions 21-27 (face centers + body center) are dropped for C3D20R conversion

## 4. Working Directory Requirements

- ccx_i8 must be run from the directory containing the .inp file (uses relative job name)
- The `-i` flag takes the job name without `.inp` extension
- Output files (.frd, .dat, .sta, .cvg, .12d) are written to the working directory
- Each FEA run must use an isolated working directory to avoid file collisions

## 5. Missing Components

| Component | Status | Notes |
|-----------|--------|-------|
| ccx.exe (PaStiX) | Broken | Crashes on Windows for quadratic elements |
| VTK Python bindings | Broken | `import vtk` fails (missing DLL: vtkRenderingAnari) |
| VTK C++ dev headers | Not found | No vtk C++ libraries in MSYS2 for Qt integration |
| clang-tidy | Not installed | Static analysis not available locally |
| ASan/UBSan | Not available | `-lasan`/`-lubsan` not installed |

The VTK limitation applies only to VTK-based visualization. The desktop now
includes a separate Qt wireframe viewer for generated C3D20R input decks; it
does not use VTK and does not render stress contours. See
[`FEA_ARCHITECTURE.md`](FEA_ARCHITECTURE.md).

## 6. Recommended Solver Configuration

- Executable: `D:\msys\ucrt64\bin\ccx_i8.exe`
- Backend: SPOOLES (symmetric sparse direct solver)
- Element type: C3D20R (20-node quadratic hexahedral, reduced integration)
- Units: N-mm-MPa (E=210000, nu=0.3)
- Output: `*NODE FILE U`, `*EL FILE S` for displacement and stress
- Max runtime: 5 minutes per job (matching existing FEAExecutionService)

## 7. Files Created During Audit

- `D:\HCU CQ\fea_scratch\brick_test\c3d20r_brick_final.inp` - Verified C3D20R patch test input
- `D:\HCU CQ\fea_scratch\brick_test\c3d20r_brick_final.frd` - Verified solver output
- `D:\HCU CQ\fea_scratch\brick_test\cube2_c3d20r.inp` - Gmsh-converted C3D20R mesh input
- `D:\HCU CQ\fea_scratch\brick_test\cube2_c3d20r.frd` - Gmsh-converted solver output
- `D:\HCU CQ\fea_scratch\brick_test\gmsh_inp2ccx.py` - C3D27-to-C3D20R converter script
- `D:\HCU CQ\fea_scratch\brick_test\msh2inp.py` - Initial .msh parser (superseded)
