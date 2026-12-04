# HSA-UQ Initial UI/UX Audit

## Current application

- Framework: Qt 6 Widgets / C++20.
- Main window: a 252 px persistent sidebar with 11 implementation-backed pages.
- Workspace: stacked, scrollable pages managed by `MainWindow`.
- State: `ProjectModel` preserves the draft configuration, CSV preview, dataset, result and report paths.
- Charts: native Qt painting in `PlotWidget`, with offline Plotly.js retained for HTML reports.
- Existing strengths: real assessment workflow, provenance badges, data tables, native plots, no fake numerical content, auditable report generation.

## Identified UX risks

1. The window is functional but uses a generic desktop-application visual hierarchy.
2. Navigation has no contextual toolbar or global command entry.
3. Light appearance is the only implemented theme despite settings being present conceptually.
4. Sidebar and icon identity do not yet communicate the welded-plate hot-spot process strongly enough.
5. Many user-visible strings are literal and the French UI is not complete.
6. The wizard exists as separate pages rather than a focused guided sequence.
7. Confirmation and unsaved-change states are not consistently explicit.
8. Baseline screenshots and visual regression evidence were not present.

## Components worth preserving

- `ProjectModel` as the in-memory application/state adapter.
- Domain-to-presentation separation.
- `PageHeader`, `MetricCard`, `SectionPanel`, `BadgeLabel`, native `PlotWidget`.
- CSV preview and mapping controls.
- Results tabs and report/export actions.
- Existing assessment, mesh and benchmark workflows.

## Redesign direction

The new shell uses an engineering-workstation identity:

- Deep industrial navy navigation.
- Cyan/blue stress-distribution signature.
- Amber hot-spot marker.
- Teal success status and amber/red warning semantics.
- Compact technical information density.
- Native charts with accessible labels and non-colour-only status text.

## Priorities implemented in this milestone

- Original HSA-UQ geometric brand assets.
- Collapsible persistent navigation.
- Contextual top toolbar.
- `Ctrl+K` command palette.
- Independent light/dark theme stylesheets.
- Persistent appearance and language preferences.
- Design-system, brand and accessibility documentation.

## Captured evidence

- [Light overview](screenshots/hsa-uq-light-window.png)
- [Dark overview](screenshots/hsa-uq-dark-window.png)

## Remaining product work

- Complete English/French translation of all literal page strings.
- Replace the separate assessment steps with a focused wizard while retaining existing configuration editing.
- Add project/assessment document tabs and unsaved-change indicators.
- Add real visual screenshots and automated interaction checks.
- Extend native chart interactions for tooltips and export.
