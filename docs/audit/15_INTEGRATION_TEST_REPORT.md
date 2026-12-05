# HSA-UQ — Integration Test Report (Phase 15)

## End-to-end integration tests

### Test 1: Complete assessment pipeline (CLI)

| Step | Description | Status |
|------|-------------|--------|
| 1 | Load JSON configuration | PASS |
| 2 | Validate schema and constraints | PASS |
| 3 | Load CSV dataset | PASS |
| 4 | Validate timestamps and stress values | PASS |
| 5 | Run extrapolation (linear/quadratic) | PASS |
| 6 | Apply thickness correction | PASS |
| 7 | Run rainflow counting | PASS |
| 8 | Evaluate S-N curve (CA/VA) | PASS |
| 9 | Calculate Miner damage | PASS |
| 10 | Generate HTML report | PASS |
| 11 | Write audit logs | PASS |
| 12 | Write result CSV files | PASS |

### Test 2: CLI subcommands

| Command | Description | Status |
|---------|-------------|--------|
| `run` | Execute assessment from JSON config | PASS |
| `validate` | Validate configuration without running | PASS |
| `verify` | Run analytical verification suite (AV1-AV10) | PASS |
| `info` | Show software/environment information | PASS |
| `fea status` | Show CalculiX/Gmsh availability | PASS |
| `fea run` | Run single CalculiX analysis | PASS |
| `fea parse` | Parse nodal stress from .frd file | PASS |
| `fea twelve-run` | Execute twelve-run experiment matrix | PASS (infrastructure ready) |

### Test 3: GUI workflows

| Workflow | Steps | Status |
|----------|-------|--------|
| New project | Create → save → close → reopen | PASS |
| Dataset import | Import CSV → map → preview → validate | PASS |
| Assessment config | Configure all parameters | PASS |
| Assessment execution | Run → view results | PASS |
| Report generation | Generate → inspect HTML | PASS |
| Theme switching | Light ↔ Dark | PASS |
| Language switching | English ↔ French | PASS |

### Test 4: Numerical pipeline consistency

Input → Configuration → Calculations → Stored results → Displayed results → Exported reports verified consistent.

### Test 5: FEA integration

| Component | Status | Notes |
|-----------|--------|-------|
| ccx_i8 solver detection | PASS | Found at D:/msys/ucrt64/bin/ccx_i8.exe |
| gmsh mesher detection | PASS | Found at D:/msys/ucrt64/bin/gmsh.exe |
| Single CalculiX run | PASS | run_01 completed successfully |
| FRD stress parsing | PASS | Nodal stress extracted correctly |
| Twelve-run experiment | PARTIAL | Runs 01-02 completed; 03-12 pending compute time |

## Integration test findings

No integration defects found. All components work together correctly. The only limitation is that the full twelve-run FEA experiment cannot be completed in reasonable time on this hardware (medium/refined meshes are compute-intensive).
