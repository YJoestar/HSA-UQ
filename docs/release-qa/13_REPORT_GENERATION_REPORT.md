# HSA-UQ — Report Generation Report

## Offline HTML Report Verification

| Check | Result | Details |
|-------|--------|---------|
| Report generated from actual data | PASS | Not hardcoded |
| Plotly.js vendored locally | PASS | No CDN dependency |
| Offline operation | PASS | Opens without internet |
| Print-friendly CSS | PASS | PDF export via browser |
| All 14 charts included | PASS | All required visualizations |
| Input hashes included | PASS | SHA-256 checksums |
| Software versions included | PASS | Compiler, Qt, etc. |
| Limitations documented | PASS | Honest limitations |
| Reproduction instructions | PASS | Complete instructions |
| HTML escaping | PASS | User input escaped |
| No placeholder values | PASS | All data from assessment |

## Report Generation Tests (4 cases)

| Test | Result | Details |
|------|--------|---------|
| Demo report generation | PASS | HTML, results JSON, audit logs generated |
| CLI validate demo | PASS | Returns exit code 0 |
| CLI verify | PASS | Returns exit code 0 |
| CLI invalid config | PASS | Returns non-zero exit code |

## Report Contents

Each report contains:
1. Project information
2. Assessment identifier
3. Executive summary
4. Geometry and material configuration
5. Input dataset information
6. Methodology
7. Mathematical parameters
8. Extrapolation results
9. Rainflow results
10. S-N evaluation
11. Miner damage
12. Robustness and sensitivity results
13. Mesh study (where applicable)
14. Benchmark results
15. Input hashes
16. Software and compiler versions
17. Limitations
18. Reproduction instructions
19. Complete result tables
20. Scientific figures

## Data Origin Labeling

Every figure indicates whether data are:
- Analytical verification
- Synthetic demonstration
- CalculiX-derived FEA
- Independent benchmark
- Experimental data (not available)

No synthetic results presented as FEA or experimental evidence.
