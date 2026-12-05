# HSA-UQ — User Journey Report (Phase 5)

## Methodology

Each journey was tested by simulating a civil/structural engineer completing the task without access to source code or developer shortcuts. Journeys were tested in both light and dark themes at 100% scaling using the actual desktop application.

## Journey A — First launch

**Objective:** New user opens HSA-UQ and understands how to begin.

**Steps tested:**
1. Launch application via `Run-HSA-UQ.cmd`
2. Observe Overview screen
3. Identify starting point

**Findings:**
- ✅ Application opens to Overview screen with clear title "HSA-UQ — Hot-Spot Analysis with Uncertainty Quantification"
- ✅ Overview explains purpose: "A traceable engineering workstation for IIW type-a welded-plate hot-spot fatigue assessment"
- ✅ Capability portfolio lists all major features
- ✅ Evidence ledger shows implementation status (IMPLEMENTED, SYNTHETIC, PENDING, NOT CLAIMED)
- ✅ Quick action buttons visible: "Load demonstration", "New assessment", "Import dataset", "Open benchmark centre", "View results"

**Issues (Moderate):**
- Five equal-weight quick action buttons with no visual indication of which to click first
- No guided onboarding for first-time users
- No "Get started" call-to-action that walks through the complete workflow

**Severity:** Moderate — slows first-time users but does not prevent task completion.

**Recommendation:** Add a "Get started" primary action that guides users through: import dataset → configure → run → view results → generate report.

---

## Journey B — Import dataset

**Objective:** Import a CSV stress history, map columns, and validate.

**Steps tested:**
1. Click "Import dataset" from Overview
2. Browse for CSV file
3. Preview imported data
4. Map columns (time, 0.4t, 0.9t, 1.0t, 1.4t)
5. Validate configuration

**Findings:**
- ✅ File browser opens correctly
- ✅ Data preview table shows first rows of CSV
- ✅ Column mapping combos available for all reference distances
- ✅ SHA-256 hash displayed for provenance
- ✅ Validation rejects invalid data (non-monotonic timestamps, NaN, Infinity, missing columns)
- ✅ Error messages are clear and actionable

**Issues (Major):**
- Column mapping requires manual selection; no auto-detection based on header names
- No indication of which columns are required for linear (2 columns) vs. quadratic (3 columns) vs. comparison (4 columns) extrapolation
- Users cannot tell if their data is valid until after clicking load
- No sample data button on the import page itself (must go to Overview first)

**Severity:** Major — users may fail to map columns correctly or not know which columns are needed.

**Recommendation:**
1. Auto-detect column mappings based on header names (time_s, sigma_0p4t_mpa, etc.)
2. Show required column count based on selected extrapolation method
3. Validate in real-time as user maps columns
4. Add "Load sample data" button on import page

---

## Journey C — Configure assessment

**Objective:** Configure plate thickness, extrapolation method, FAT class, CA/VA convention, and robustness.

**Steps tested:**
1. Navigate to Assessment Configuration
2. Set plate thickness (30 mm)
3. Select extrapolation method (linear/quadratic/comparison)
4. Configure S-N parameters (FAT class, m1, m2, N_C, N_knee, N_cut)
5. Select CA or VA convention
6. Configure thickness correction
7. Configure robustness intervals (optional)
8. Validate configuration

**Findings:**
- ✅ All parameters have input controls (combo boxes, spin boxes, checkboxes)
- ✅ Validation rejects invalid configurations (schema version, unsupported joint type, invalid S-N parameters)
- ✅ User-supplied extrapolation weights are rejected (computed from method + distances)
- ✅ Thickness correction applies only when t > tref
- ✅ CA and VA conventions are clearly separated

**Issues (Major):**
- Form is dense with ~15 parameters presented at once
- No engineering context for parameters (N_C, N_knee, m1, m2 are technical abbreviations)
- No sensible defaults; users must know typical FAT class values (90 MPa for IIW)
- Robustness reference-distance intervals use "lower"/"upper" without explaining engineering meaning
- No way to save configuration as a template for reuse

**Severity:** Major — form density and lack of context may cause configuration errors.

**Recommendation:**
1. Group parameters into collapsible sections (Extrapolation, Rainflow, S-N Curve, Thickness, Robustness)
2. Add inline parameter descriptions explaining engineering meaning
3. Provide sensible defaults (FAT=90 MPa, m1=3, m2=5, N_C=2×10⁶, N_knee=10⁷, N_cut=10⁸)
4. Add "Save as template" and "Load template" options

---

## Journey D — Execute assessment

**Objective:** Run a complete assessment and observe progress.

**Steps tested:**
1. Navigate to Run Assessment
2. Verify readiness indicators
3. Click "Run"
4. Observe progress/log
5. View result summary

**Findings:**
- ✅ Readiness indicator shows when configuration is valid
- ✅ Run button executes complete pipeline
- ✅ Log pane shows execution steps
- ✅ Result summary shows damage, criticality, cycle count
- ✅ Report generation available after run

**Issues (Major):**
- No progress bar; users cannot estimate completion time
- Log-only feedback is not visually prominent
- No cancellation for long-running assessments
- No indication of which stage of the pipeline is executing

**Severity:** Major — users may think the application has frozen during long assessments.

**Recommendation:**
1. Add progress bar with pipeline stage indicators
2. Add cancellation support
3. Show current pipeline stage (extrapolation → rainflow → S-N → damage)

---

## Journey E — Interpret results

**Objective:** Understand hot-spot stress, damage, cycles, and sensitivity.

**Steps tested:**
1. Navigate to Results
2. Review summary (damage, criticality, hot-spot stress)
3. Browse rainflow histogram
4. Review S-N curve
5. Check sensitivity/robustness results

**Findings:**
- ✅ All calculated values displayed with units (MPa, cycles, dimensionless)
- ✅ Rainflow histogram shows cycle counts by range
- ✅ S-N curve shows CA/VA branches
- ✅ Miner damage shown with per-bin contributions
- ✅ Criticality flag (D ≥ 1) displayed
- ✅ Evidence provenance labels shown

**Issues (Major):**
- Key results (total damage, hot-spot stress) not visually prioritized — buried among other data
- No plain-language explanation of what results mean
- Criticality flag (D ≥ 1) not visually emphasized — described as codified design index, not failure threshold
- S-N curve is static; no hover, zoom, or series toggling
- Applied cycle locations not clearly shown on S-N curve

**Severity:** Major — engineers may misinterpret results or miss critical information.

**Recommendation:**
1. Add primary results dashboard at top with large metric values (damage, hot-spot stress, criticality)
2. Add plain-language explanations for each result
3. Emphasize criticality with color and text
4. Make S-N curve interactive (hover, zoom, toggle series)

---

## Journey F — Generate report

**Objective:** Generate and review HTML assessment report.

**Steps tested:**
1. Navigate to Results or Run Assessment
2. Click "Generate report"
3. Review generated HTML report
4. Open report in browser

**Findings:**
- ✅ HTML report generated from actual assessment data (not hardcoded)
- ✅ Report opens offline (Plotly.js vendored locally, no CDN)
- ✅ Print-friendly CSS for PDF export via browser
- ✅ All 14 required charts included
- ✅ Input hashes and software versions included
- ✅ Limitations and reproduction instructions included

**Issues (Moderate):**
- No report configuration options (cannot select sections or figures)
- No report preview before generation
- No direct PDF export (must use browser print)
- Report language follows application language; no per-report language override

**Severity:** Moderate — report works but lacks customization options.

**Recommendation:**
1. Add report configuration dialog (section selection, figure selection)
2. Add report preview
3. Consider direct PDF export as future enhancement

---

## Journey summary

| Journey | Critical issues | Major issues | Moderate issues | Minor issues |
|---------|----------------|--------------|-----------------|--------------|
| A — First launch | 0 | 0 | 1 | 0 |
| B — Import dataset | 0 | 1 | 0 | 1 |
| C — Configure assessment | 0 | 1 | 0 | 1 |
| D — Execute assessment | 0 | 1 | 0 | 0 |
| E — Interpret results | 0 | 1 | 0 | 0 |
| F — Generate report | 0 | 0 | 1 | 0 |
| **Total** | **0** | **3** | **2** | **2** |

**Overall assessment:** The application is functional and numerically correct. The most significant UX gaps are in dataset import (no auto-detection), assessment configuration (form density, no context), run assessment (no progress), and results interpretation (no engineering explanation, criticality not prominent).
