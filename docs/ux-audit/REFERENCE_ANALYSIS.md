# HSA-UQ — UX Reference Analysis (Phase 3)

## Reference systems studied

| System | Domain | Relevance to HSA-UQ |
|--------|--------|---------------------|
| Siemens Simcenter | FEA / engineering simulation | Complex project workflows, result trees, comparison views |
| ANSYS Mechanical | Engineering simulation | Parameter setup, solve/monitor, result visualization |
| COMSOL Multiphysics | Multiphysics simulation | Parameterized studies, sweep tables, result reports |
| SolidWorks | CAD / engineering | Feature tree, property managers, rollback |
| MATLAB | Technical computing | Script editor, workspace browser, figure window |
| Microsoft Fluent 2 | General desktop | Neutral surfaces, modern navigation, restrained accents |
| IBM Carbon | Enterprise applications | Layered neutral surfaces, consistent components, dark/light |
| GitHub Primer | Web / developer tools | Reusable design tokens, accessible controls |
| Atlassian Design System | Enterprise collaboration | Typography, spacing, navigation, form elements |

## Design patterns adopted

| Pattern | Source | Application in HSA-UQ | Rationale |
|---------|--------|----------------------|-----------|
| Layered neutral surfaces | IBM Carbon, Fluent 2 | Window (#F4F6F8), surface (#FFFFFF), elevated (#F8FAFC) | Distinct section separation without shadows |
| Restrained accent color | Fluent 2, Carbon | Primary action #245A7A / #2B6594 | Professional engineering aesthetic, not consumer-facing |
| Semantic status colors | Atlassian, GitHub | Teal success, amber warning, red critical | Immediate status recognition without text |
| Contextual toolbar | Fluent 2 | Actions relevant to current page | Reduces cognitive load, keeps primary actions visible |
| Collapsible navigation | Carbon, Fluent | Sidebar collapses to 76 px | Maximizes workspace for results and charts |
| Command palette | GitHub, VS Code | Ctrl+K for page navigation and actions | Fast access for power users |
| Model/view separation | Qt | QTableWidget with data model | Efficient handling of tabular results |
| Empty states | Atlassian | Guidance when no data/results | Prevents user confusion on first launch |
| Provenance badges | Custom (HSA-UQ) | Analytical/synthetic/FEA/benchmark/experimental | Evidence transparency, prevents misrepresentation |

## Design patterns deliberately NOT adopted

| Pattern | Reason |
|---------|--------|
| Glassmorphism | Decorative, reduces readability of technical data |
| Excessive rounded cards | Consumer aesthetic, inappropriate for engineering software |
| Animations | Distracting, no engineering value |
| Emoji icons | Unprofessional for engineering context |
| Gradient backgrounds | Reduces text readability |
| Dark mode as default | Engineers often work in well-lit offices; light is default |
| Mobile-first responsive | Desktop application, fixed workstation use |

## Typography decisions

| Role | Size | Weight | Rationale |
|------|------|--------|-----------|
| Page title | 24 pt | 700 | Clear page identification at 100% scaling |
| Section heading | 15 pt | 650 | Clear section boundaries |
| Body text | 11 pt | 400 | Readable at 100% scaling for engineering text |
| Secondary text | 10.5 pt | 400 | Subordinate information, still readable |
| Metric value | 22 pt | 650 | Key results (damage, hot-spot stress) stand out |
| Badge | 8.5 pt | 650 | Compact status indicators |

## Color system

| Role | Light | Dark | Usage |
|------|-------|------|-------|
| Window background | #F4F6F8 | #151B22 | Main application background |
| Primary surface | #FFFFFF | #1D2630 | Panels, cards |
| Secondary surface | #F8FAFC | #202B37 | Inputs, hover states |
| Tertiary surface | #EEF2F6 | #253140 | Headers, scrollbars |
| Main text | #17212F | #EDF2F7 | Primary body text |
| Secondary text | #526174 | #B3BFCC | Secondary labels, captions |
| Border | #D9E1E8 | #394858 | Component boundaries |
| Primary action | #245A7A | #2B6594 | Primary buttons, active states |
| Accent teal | #0F766E | #65B8AC | Success, verified |
| Hot-spot amber | #C58A32 | #E3B15C | Hot-spot markers, warnings |
| Critical red | #B3261E | #F07777 | Critical damage (D ≥ 1), invalid state |

## Chart color conventions

| Series | Light | Dark | Usage |
|--------|-------|------|-------|
| Primary calculated | #245A7A | #2B6594 | Main calculated result |
| Reference / teal | #0F766E | #65B8AC | Reference or successful series |
| Hot-spot / amber | #C58A32 | #E3B15C | Hot-spot marker or threshold |
| Critical / red | #B3261E | #F07777 | Critical or invalid state |

All chart colors maintain ≥ 3:1 contrast against their plot backgrounds in both themes.

## Spacing system (4 px grid)

| Token | Value | Usage |
|-------|-------|-------|
| Page margin X | 30 px | Page horizontal margins |
| Page margin top | 24 px | Page top margin |
| Page margin bottom | 32 px | Page bottom margin |
| Section gap | 16 px | Gap between sections |
| Card gap | 12 px | Gap between cards |
| Card padding | 16 px | Card inner padding |
| Control height | 32 px | Standard control height |
| Nav item height | 38 px | Navigation item height |
| Toolbar height | 56 px | Top toolbar height |
| Sidebar width | 256 px | Expanded sidebar |
| Sidebar collapsed | 76 px | Collapsed sidebar |

## Shape tokens

| Token | Value | Usage |
|-------|-------|-------|
| radiusSmall | 4 px | Badges, inputs |
| radiusMedium | 6 px | Panels, cards |
| radiusLarge | 10 px | Dialogs |

Shadows are avoided; separation is provided by borders and background levels.

## Accessibility targets (WCAG 2.2 AA)

| Element | Minimum contrast | Achieved (light/dark) |
|---------|-----------------|----------------------|
| Normal text | 4.5:1 | 16.22:1 / 13.59:1 |
| Large text | 3:1 | Exceeds |
| Component boundaries | 3:1 | Exceeds |
| Disabled controls | Exempt | Visually subdued but identifiable |

## Evidence transparency rules

1. Every figure indicates data origin: analytical verification, synthetic demonstration, CalculiX-derived FEA, independent benchmark, or experimental data.
2. Synthetic results are never presented as FEA evidence.
3. Analytical verification is never presented as physical validation.
4. Criticality (D ≥ 1) is described as a codified design index, not a universal physical failure threshold.
5. Provenance badges use text labels in addition to color.
