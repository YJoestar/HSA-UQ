# HSA-UQ CalculiX Integration

## Solver Detection

The HSA-UQ application detects the CalculiX solver at startup:

| Priority | Executable | Backend | Status |
|----------|-----------|---------|--------|
| 1 | `ccx_i8.exe` | SPOOLES | **Working** |
| 2 | `ccx.exe` | PaStiX | **Broken on Windows** |

### ccx.exe (PaStiX)
- Crashes with access violation (0xC0000005) on C3D8/C3D20R elements
- Not usable for this FEA integration on Windows

### ccx_i8.exe (SPOOLES)
- Works correctly with C3D8 and C3D20R elements
- Verified with C3D20R brick patch test (exit code 0)
- Selected backend for HSA-UQ FEA integration

Path: `D:\msys\ucrt64\bin\ccx_i8.exe`
Version: CalculiX 2.23 i8

## Input Deck Format

CalculiX input decks use N-mm-MPa units:

```
*HEADING
HSA-UQ welded plate - C3D20R
*NODE
<node definitions>
*ELEMENT, TYPE=C3D20R, ELSET=Eall
<element connectivity>
*ELSET, ELSET=Eall
<element set>
*MATERIAL, NAME=steel
*ELASTIC
210000.0, 0.3
*SOLID SECTION, ELSET=Eall, MATERIAL=steel
*BOUNDARY
<fixed BCs: x=0 face encastre>
<loaded BCs: x=L face prescribed ux>
*STEP
*STATIC
*NODE FILE
U
*EL FILE
S
*END STEP
```

## Load Calculation

Nominal stress = 100 MPa
Plate cross-section area A = H × t = 50 × 10 = 500 mm²
Total load F = σ × A = 100 × 500 = 50,000 N

Applied as prescribed displacement: ux = σ × L / E = 100 × 200 / 210000 = 0.095238 mm

## Solver Execution

Each CalculiX job:
1. Runs from an isolated working directory
2. Uses `-i <jobname>` flag (no .inp extension)
3. Produces .frd, .dat, .sta, .cvg output files
4. SHA-256 checksums computed for all files
5. 5-minute maximum runtime per job

## Results

| Mesh | Weld | Elements | CCX exit | `.frd` output | Status |
|------|------|----------:|----------:|---------------|--------|
| Coarse | Without | 2,957 | 0 | Produced | PASSED |
| Coarse | With | 3,029 | 0 | Produced | PASSED |
| Medium | Without | 11,593 | 0 | Produced | PASSED |
| Medium | With | 11,670 | 0 | Produced | PASSED |
| Refined, local 0.5/1.0 mm sizing | Without | 13,380 | 0 | Produced | PASSED |
| Refined, local 0.5/1.0 mm sizing | With | 14,190 | 0 | Produced | PASSED |

The refined element counts differ from the earlier uniform 0.5 mm mesh
estimates: refinement is local around the weld toe/reference points, with
1.0 mm sizing in the far field. The refined results and fatigue assessment
outputs are recorded in [FEA_REFINED_WORKFLOW.md](../FEA_REFINED_WORKFLOW.md).
These cases do not complete the twelve-run matrix or establish mesh
convergence.

## File Locations

- Solver: `D:\msys\ucrt64\bin\ccx_i8.exe`
- Input decks: Project root (`plate_*.inp`)
- Experiment results: `fea/experiments/run_*/`
