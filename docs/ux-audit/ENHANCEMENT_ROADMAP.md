# HSA-UQ — UX Enhancement Roadmap (Phase 12)

## Prioritization criteria

| Priority | Description |
|----------|-------------|
| P0 | Incorrect or misleading results presentation; data corruption; task-blocking problems |
| P1 | Major usability defects; broken workflows; unreadable important controls |
| P2 | Significant visualization, navigation and efficiency improvements |
| P3 | Optional refinements and cosmetic improvements |

## P0 — Critical (fix immediately)

None identified. No incorrect or misleading results presentation, no data corruption, no task-blocking problems found.

## P1 — Major (implement)

| ID | Problem | Proposed solution | User benefit | Effort | Dependencies |
|----|---------|-------------------|--------------|--------|--------------|
| P1-01 | Dataset import: no column auto-detection; users don't know which columns required for linear vs quadratic | Auto-detect column mappings from header names; show required column count based on extrapolation method; real-time validation during preview | Users import data faster with fewer errors; clear guidance on required columns | Medium | CSV parsing module |
| P1-02 | Assessment configuration: form too dense (~15 parameters); no engineering context for N_C, N_knee, etc. | Group into collapsible sections (Extrapolation, Rainflow, S-N Curve, Thickness, Robustness); add inline parameter descriptions; sensible defaults (FAT=90, m1=3, m2=5, N_C=2e6, N_knee=1e7, N_cut=1e8) | Users configure faster with fewer errors; understand what each parameter means | Medium | Configuration model |
| P1-03 | Run assessment: no progress bar; no cancellation; log-only feedback | Add progress bar with pipeline stage indicators (extrapolation → rainflow → S-N → damage); add cancellation support | Users know assessment is progressing; can cancel long runs | Medium | Assessment service (needs progress reporting) |
| P1-04 | Results: key results (damage, hot-spot stress) not visually prioritized; no engineering interpretation; criticality not prominent | Add primary results dashboard with large metric values; add plain-language explanations for each result; emphasize criticality with color and text | Engineers immediately understand key results; criticality is impossible to miss | Medium | Result model, GUI pages |
| P1-05 | S-N curve: static image; no hover, zoom, series toggle; applied cycle locations not clear | Make S-N curve interactive with Plotly: hover for exact values, zoom, toggle CA/VA branches, highlight applied cycle locations | Engineers can explore S-N relationship; understand which cycles drive damage | High | PlotWidget or HTML report integration |

## P2 — High-value (implement where reasonable)

| ID | Problem | Proposed solution | User benefit | Effort | Dependencies |
|----|---------|-------------------|--------------|--------|--------------|
| P2-01 | First launch: no guided onboarding; five equal-weight quick actions | Add "Get started" primary action guiding: import → configure → run → view → report | New users understand workflow immediately | Low | Main window |
| P2-02 | Dropdown popups: verify readability across all themes and scaling (already fixed, verify) | Verify all combo popups at 100/125/150% in both themes | Consistent dropdown readability | Low | Theme system |
| P2-03 | Empty states: no guidance when no data/results available | Add empty state guidance on all pages explaining what to do next | Users never stuck wondering what to do | Low | Each page |
| P2-04 | Loading states: no visual indication during computation | Add loading indicators during CSV import, assessment execution, report generation | Users know application is working | Low | Assessment service |
| P2-05 | Keyboard navigation: not fully verified | Full keyboard navigation test; ensure tab order is logical | Accessibility compliance | Low | All widgets |
| P2-06 | Sensitivity analysis page: minimal content | Implement full sensitivity analysis workflow with parameter sweeps | Engineers can perform sensitivity studies | High | Domain layer, GUI page |
| P2-07 | Report customization: no section/figure selection; no preview | Add report configuration dialog; add report preview | Users generate targeted reports | Medium | Report generator |
| P2-08 | Chart interactivity: native PlotWidget lacks hover, zoom, export | Add hover tooltips to native PlotWidget; add series visibility toggles | Engineers can explore charts in desktop app | Medium | PlotWidget |

## P3 — Optional (future releases)

| ID | Problem | Proposed solution | User benefit | Effort |
|----|---------|-------------------|--------------|--------|
| P3-01 | Direct PDF export: not implemented; browser print only | Add direct PDF export via Qt print engine | Convenience for users | Medium |
| P3-02 | Assessment templates: save/load configuration templates | Template save/load dialog | Reuse common configurations | Low |
| P3-03 | Recent projects/files: quick access from Overview | Recent items list on Overview | Faster project access | Low |
| P3-04 | Assessment comparison: side-by-side comparison of two assessments | Comparison view with delta calculations | Understand configuration impact | High |
| P3-05 | Dark mode as user preference: currently light is default | Remember user theme choice (already implemented) | N/A — already done | N/A |

## Items explicitly NOT implemented (out of scope)

| Item | Reason |
|------|--------|
| Glassmorphism, gradients, animations | Decorative, reduces engineering readability |
| Emoji icons | Unprofessional for engineering context |
| Mobile-first responsive design | Desktop application |
| General FEA solver | Out of research scope (thesis explicitly excludes) |
| Weld-root fatigue assessment | Out of research scope |
| Effective notch stress analysis | Out of research scope |
| Multiaxial critical-plane fatigue | Out of research scope |
| Probabilistic rainflow propagation | Out of research scope |
| Experimental validation | No experimental evidence available |

## Implementation order

1. P1-05 (S-N interactivity) — most impactful for engineering interpretation
2. P1-04 (results dashboard) — most impactful for result clarity
3. P1-01 (import auto-detection) — most impactful for first-time success
4. P1-02 (configuration grouping) — reduces configuration errors
5. P1-03 (progress bar) — improves run experience
6. P2-01 through P2-08 — efficiency improvements as time permits
