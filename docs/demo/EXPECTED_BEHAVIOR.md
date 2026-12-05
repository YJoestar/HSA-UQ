# HSA-UQ Classroom Demonstration — Expected Behavior

## What Happens When You Click "RUN DEMO"

1. **Dataset Generation:** A synthetic analytical stress history is generated
   programmatically (not loaded from a pre-existing file). The field is
   σ(x/t,t) = a(t) + b(t)·(x/t) + c(t)·(x/t)² with block-program amplitude.

2. **Four Assessments Execute:** The same dataset is assessed four times:
   - Linear extrapolation + VA convention
   - Quadratic extrapolation + VA convention
   - Linear extrapolation + CA convention
   - Quadratic extrapolation + CA convention

3. **Validation Runs:** Each scenario is checked against analytical expectations:
   - Extrapolation weights sum to one
   - Rainflow Appendix A example reproduces correctly
   - Hot-spot stress matches analytical values (40.5 MPa linear, 45.0 MPa quadratic)
   - Thickness correction factor matches (t_ref/t)^n_t = 0.9642
   - Miner damage equals bin sum n_i/N_i
   - CA damage does not exceed VA damage for the same history

4. **HTML Report Generated:** `HSA-UQ_Classroom_Demonstration_Report.html`
   is created with Plotly.js charts (vendored locally, works offline).

5. **Results Workspace Opens:** The DemoResultsPage displays all results with
   tabs for Overview, Stress Histories, Extrapolation, Rainflow, S-N Curves,
   Miner Damage, Thickness Correction, Robustness, Audit, and FEA Study.

## Expected Numerical Results

| Scenario | Hot-Spot Range (uncorrected) | Hot-Spot Range (corrected) | Miner Damage |
|----------|------------------------------|----------------------------|--------------|
| Linear VA | 40.5 MPa | 39.05 MPa | ~1.8e-7 |
| Quadratic VA | 45.0 MPa | 43.39 MPa | ~3.0e-7 |
| Linear CA | 40.5 MPa | 39.05 MPa | 0 |
| Quadratic CA | 45.0 MPa | 43.39 MPa | 0 |

## Key Teaching Points

1. **Extrapolation matters:** Linear and quadratic give different hot-spot stresses
   (40.5 vs 45.0 MPa) for the same reference data because the field is quadratic.

2. **Convention matters:** CA gives zero damage for low-amplitude cycles while VA
   captures secondary-branch damage.

3. **Thickness correction matters:** A 30 mm plate gets a 0.9642 correction factor
   (t_ref/t)^0.2 = (25/30)^0.2.

4. **All results are traceable:** Every number in the report traces back to the
   input CSV and the C++ computational engine. SHA-256 checksums are recorded.

## What the Demonstration Does NOT Show

- Finite-element analysis results (no CalculiX solver is used)
- Experimental fatigue data (no physical testing)
- Probabilistic uncertainty propagation (robustness is deterministic sampling)
- Multiaxial fatigue or critical-plane methods
- Weld-root fatigue assessment
