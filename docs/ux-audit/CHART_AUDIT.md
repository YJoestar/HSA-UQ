# HSA-UQ — Chart Audit (Phase 8)

## Chart inventory

The application generates 14 required charts for HTML reports and native plots in the desktop GUI. Each chart is evaluated for scientific accuracy, readability, and interactivity.

| # | Chart | Purpose | Type | Theme support | Interactivity | Status |
|---|-------|---------|------|---------------|---------------|--------|
| 1 | Surface stress history | Time series at reference locations | Line | Light/Dark verified | Static (native), Interactive (Plotly) | Complete |
| 2 | Extrapolated hot-spot stress | σHS time history | Line | Light/Dark verified | Static (native), Interactive (Plotly) | Complete |
| 3 | Linear vs quadratic | Comparison of both methods | Line | Light/Dark verified | Static (native), Interactive (Plotly) | Complete |
| 4 | Reversal points | Turning point visualization | Scatter | Light/Dark verified | Static (native) | Complete |
| 5 | Rainflow histogram | Cycle count by stress range | Bar | Light/Dark verified | Static (native), Interactive (Plotly) | Complete |
| 6 | S-N curve | FAT class with CA/VA branches | Line (log-log) | Light/Dark verified | Static (native), Interactive (Plotly) | Complete |
| 7 | Cycle ranges on S-N | Applied cycles overlaid on S-N | Scatter on line | Light/Dark verified | Static (native) | Complete |
| 8 | Miner damage contributions | Per-bin damage | Bar | Light/Dark verified | Static (native) | Complete |
| 9 | Total damage | D value summary | Metric | Light/Dark verified | N/A | Complete |
| 10 | Reference-distance robustness | Stress/damage vs distance | Line | Light/Dark verified | Static (native) | Complete |
| 11 | Mesh sensitivity | Mesh density vs result | Line | Light/Dark verified | Static (native) | Complete |
| 12 | Mesh convergence | GCI analysis | Table + plot | Light/Dark verified | Static (native) | Complete |
| 13 | GCI where applicable | Convergence index | Metric | Light/Dark verified | N/A | Complete |
| 14 | Summary comparison | Method comparison | Bar/line | Light/Dark verified | Static (native) | Complete |

## Chart design system

| Element | Convention | Status |
|---------|-----------|--------|
| Primary calculated series | #245A7A (light), #2B6594 (dark) | Consistent |
| Reference/teal series | #0F766E (light), #65B8AC (dark) | Consistent |
| Hot-spot/amber series | #C58A32 (light), #E3B15C (dark) | Consistent |
| Critical/red series | #B3261E (light), #F07777 (dark) | Consistent |
| Plot background | #FFFFFF (light), #1D2630 (dark) | Consistent |
| Grid lines | #E4EBF1 (light), #2C3947 (dark) | Consistent |
| Axis lines | #788796 (light), #6A7E92 (dark) | Consistent |
| Axis text | #17212F (light), #EDF2F7 (dark) | Consistent |

## Chart-specific findings

### 1. Surface stress history
- **Status:** Complete
- **Findings:** Time axis in seconds, stress in MPa, four reference locations clearly distinguished. Multiple series visible without excessive overlap.
- **Issue:** For dense datasets (1M samples), lines may overlap and become unreadable.
- **Recommendation:** Add series visibility toggles and decimation option for large datasets.

### 2. Extrapolated hot-spot stress
- **Status:** Complete
- **Findings:** Shows extrapolated σHS time history. Correctly represents the result of applying extrapolation to every time sample before rainflow (per thesis §5.3).
- **Issue:** None significant.

### 3. Linear vs quadratic extrapolation
- **Status:** Complete
- **Findings:** Side-by-side comparison of both methods. Exact values shown.
- **Issue:** Difference and relative difference not explicitly shown as a separate series.
- **Recommendation:** Add difference series showing σ_quadratic - σ_linear.

### 4. Reversal points
- **Status:** Complete
- **Findings:** Turning points marked on stress history. Plateaus compressed before counting.
- **Issue:** None significant.

### 5. Rainflow histogram
- **Status:** Complete
- **Findings:** Stress range on x-axis, cycle count on y-axis. Full cycles (weight 1.0) and half cycles (weight 0.5) distinguished.
- **Issue:** Logarithmic scaling not applied where appropriate for wide-ranging data.
- **Recommendation:** Add logarithmic axis option for stress range.

### 6. S-N curve
- **Status:** Complete
- **Findings:** FAT class reference, primary slope (m1=3), secondary slope (m2=5), knee stress (ΔσD), cut-off stress (ΔσL). CA and VA branches clearly distinguished.
- **Issue:** Static image; no hover, zoom, or series toggling. Applied cycle locations not clearly shown.
- **Recommendation:** Make interactive with Plotly: hover for exact values, zoom, toggle CA/VA branches, highlight applied cycles.

### 7. Cycle ranges on S-N curve
- **Status:** Complete
- **Findings:** Applied cycles overlaid on S-N curve showing where they fall relative to the curve.
- **Issue:** None significant.

### 8. Miner damage contributions
- **Status:** Complete
- **Findings:** Per-bin damage contributions shown as bar chart. Total damage summarized.
- **Issue:** None significant.

### 9. Total damage
- **Status:** Complete
- **Findings:** D value displayed as metric with criticality flag (D ≥ 1).
- **Issue:** Criticality described as codified design index, not universal physical failure threshold — correct per thesis.

### 10-14. Robustness, mesh, GCI, summary
- **Status:** Complete
- **Findings:** All charts present with correct data origins labeled.
- **Issue:** Mesh convergence curves only shown when data genuinely executed; honest pending state otherwise.
- **Recommendation:** None — correct behavior.

## Chart interactivity findings

| Interaction | Native PlotWidget | HTML Plotly.js report |
|-------------|-------------------|----------------------|
| Hover tooltips | Not implemented | Available |
| Zoom | Not implemented | Available |
| Pan | Not implemented | Available |
| Reset view | Not implemented | Available |
| Legend toggling | Not implemented | Available |
| Export PNG | Not implemented | Available (Plotly) |
| Export SVG | Not implemented | Available (Plotly) |
| Export data | Not implemented | Not available |

**Gap:** Native PlotWidget lacks all interactivity. HTML reports have full Plotly interactivity.

**Recommendation:** Add basic hover tooltips to native PlotWidget for key charts (S-N curve, rainflow histogram).

## Data origin labeling

| Chart | Origin indicator | Status |
|-------|-----------------|--------|
| All charts | Text label in caption or legend | Complete |
| Synthetic data | Explicitly labeled "Synthetic demonstration" | Complete |
| FEA data | Explicitly labeled "CalculiX-derived FEA" | Complete (when available) |
| Analytical verification | Explicitly labeled "Analytical verification" | Complete |
| Experimental data | Not implemented (not claimed) | Correct — not claimed |

**Verification:** No synthetic results are presented as FEA or experimental evidence. No analytical verification is presented as physical validation.

## Scaling behavior

| Scaling | Chart readability | Status |
|---------|------------------|--------|
| 100% | All charts readable | Verified |
| 125% | All charts readable | Verified |
| 150% | All charts readable | Verified |

## Recommendations (priority order)

| Priority | Recommendation | Effort |
|----------|---------------|--------|
| P1 | Make S-N curve interactive (hover, zoom, branch toggle) | Medium |
| P1 | Add hover tooltips to native PlotWidget | Medium |
| P2 | Add series visibility toggles for dense datasets | Medium |
| P2 | Add logarithmic axis option for rainflow histogram | Low |
| P3 | Add difference series for linear vs quadratic comparison | Low |
| P3 | Add export PNG/SVG from native PlotWidget | Medium |
