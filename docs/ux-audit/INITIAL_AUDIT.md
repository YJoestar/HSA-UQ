# HSA-UQ — Initial UI/UX Audit (Phase 0)

## Audit baseline

| Item | Value |
|------|-------|
| Audit date | 2026-12-05 |
| Application | HSA-UQ — Hot-Spot Analysis with Uncertainty Quantification |
| Version | 1.0.0 |
| Framework | Qt 6 Widgets / C++20 |
| Resolution | 1920 × 1080 (primary), 125% and 150% scaling |
| Themes | Light and dark |
| Languages | English and French |

## Existing screens (12 pages)

| Page | Class | Purpose |
|------|-------|---------|
| Overview | `OverviewPage` | Application identity, capability portfolio, evidence ledger, quick actions |
| New Assessment | `NewAssessmentPage` | Project provenance and geometry/material configuration |
| Import Dataset | `ImportDatasetPage` | CSV import, column mapping, data preview |
| Assessment Configuration | `ConfigurationPage` | Extrapolation method, rainflow convention, S-N parameters, CA/VA, thickness correction, robustness |
| Run Assessment | `RunAssessmentPage` | Execute assessment, progress log, report generation |
| Results | `ResultsPage` | Results tabs (summary, history, rainflow, S-N), export, report |
| Sensitivity Analysis | `SensitivityPage` | Configuration comparison, sensitivity results |
| Mesh Study | `MeshStudyPage` | Mesh convergence, GCI analysis |
| Benchmark Centre | `BenchmarkPage` | Verification runner (AV1–AV10) |
| Project History | `HistoryPage` | Previous assessments, report access |
| Settings / About | `SettingsPage` | Appearance, language, directories, about |
| FEA Integration | `FEAPage` | CalculiX solver status, twelve-run experiment |

## Shell components

- **Sidebar**: 256 px persistent navigation with 12 items, collapsible to 76 px
- **Toolbar**: Contextual top toolbar (56 px) with search/command palette (Ctrl+K), theme toggle, language selector
- **Page stack**: `QStackedWidget` with scrollable pages
- **Status bar**: Application status and readiness indicators
- **Menu bar**: File, Assessment, View, Help menus

## Reusable components

| Component | Purpose |
|-----------|---------|
| `PageHeader` | Page title, subtitle, context badge, contextual actions |
| `MetricCard` | Label, value, engineering unit display |
| `SectionPanel` | Titled group with optional explanatory subtitle |
| `BadgeLabel` | Provenance and status semantics (analytical, synthetic, verified, etc.) |
| `PlotWidget` | Native Qt engineering plot with scientific axes |
| `QTableWidget` | Data tables for results, history, sensitivity |

## Identified UX problems (baseline)

### A. Navigation and information architecture

1. **No clear primary action**: The Overview screen presents multiple equal-weight buttons ("Load demonstration", "New assessment", "Import dataset", "Open benchmark centre", "View results") without guiding the user toward the most common first action.
2. **Sidebar lacks visual hierarchy**: All 12 navigation items have equal visual weight; no grouping by workflow phase (setup, run, results, administration).
3. **No breadcrumbs**: Users cannot see their current location in the assessment workflow.
4. **Command palette discoverability**: `Ctrl+K` command palette exists but is not visually indicated anywhere.

### B. Dataset import workflow

1. **Column mapping is not self-explanatory**: Users must manually map CSV columns to reference distances (0.4t, 0.9t, 1.0t, 1.4t) without clear guidance on which columns are required for linear vs. quadratic extrapolation.
2. **No auto-detection**: The application does not suggest column mappings based on header names.
3. **Validation feedback is delayed**: Users only learn about invalid data after attempting to load, not during preview.

### C. Assessment configuration

1. **Overwhelming form density**: All parameters (extrapolation, rainflow, S-N, thickness, robustness) are presented at once without progressive disclosure.
2. **No sensible defaults**: Users must manually enter FAT class, m1, m2, N_C, N_knee, N_cut without guidance on typical values.
3. **Missing engineering context**: Parameter labels use technical abbreviations (N_C, N_knee) without explaining their engineering meaning.
4. **Robustness settings are obscure**: Reference-distance intervals are presented as a table without explaining what "lower" and "upper" mean for the assessment.

### D. Run assessment

1. **No progress estimation**: The run button provides no indication of how long the assessment will take.
2. **Log-only feedback**: Progress is shown only as text in a log pane; no progress bar or visual indicator.
3. **No cancellation**: Long-running assessments cannot be cancelled.

### E. Results presentation

1. **Results buried in tabs**: Key results (damage, hot-spot stress) are spread across multiple tabs without a clear primary view.
2. **No engineering interpretation**: Numerical values are presented without plain-language explanations of what they mean.
3. **Criticality not visually prominent**: The Miner damage criticality flag (D ≥ 1) is not visually emphasized.
4. **S-N curve not interactive**: The S-N curve is a static image; no hover, zoom, or series toggling.

### F. Visual design

1. **Mixed surface levels**: Some surfaces use pure white (#FFFFFF) while others use near-white (#F4F6F8), creating subtle but visible inconsistencies.
2. **Dropdown popups**: Previously identified as unreadable; now fixed but should be verified across all themes and scaling factors.
3. **No empty states**: Pages show no guidance when no data or results are available.
4. **No loading states**: No visual indication during data loading or computation.

### G. Accessibility

1. **Color-only information**: Some status indicators may rely on color alone without text labels.
2. **Focus indicators**: Not verified across all controls.
3. **Font sizes**: Some secondary labels at 8.5–10 pt may be small for some users at 100% scaling.

## Screenshot evidence captured

Baseline screenshots captured at `docs/ux-audit/screenshots/baseline/`:

| Scaling | Light theme | Dark theme |
|---------|-------------|------------|
| 100% (1920×1080) | 12 pages + dropdown + menu | 12 pages + dropdown + menu |
| 125% | 12 pages + dropdown + menu | 12 pages + dropdown + menu |
| 150% | 12 pages + dropdown + menu | 12 pages + dropdown + menu |

Pages captured: overview, new-assessment, dataset-import, assessment-configuration, run-assessment, results, sensitivity, mesh-study, benchmark, history, settings, fea-integration.

## Positive findings

- Domain-to-presentation separation is clean (no engineering calculations in GUI)
- All values carry explicit units
- Evidence provenance is tracked (analytical, synthetic, FEA, benchmark, experimental)
- No synthetic results are presented as FEA or experimental evidence
- WCAG 2.2 AA contrast verified (50 checks per theme, 0 failures)
- UI acceptance self-test passes (18 checks, 0 failures)
- 52/52 unit tests pass (Debug and Release)

## Recommended next steps

1. Create screen-by-screen audit matrix (`SCREEN_AUDIT_MATRIX.csv`)
2. Test complete user journeys (`USER_JOURNEY_REPORT.md`)
3. Audit scientific charts (`CHART_AUDIT.md`)
4. Audit results presentation
5. Implement P0/P1 UX enhancements
6. Create enhancement roadmap (`ENHANCEMENT_ROADMAP.md`)
