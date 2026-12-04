# HSA-UQ Design System

## Brand principles

- Industrial reliability: navy structures, restrained borders and predictable spacing.
- Scientific precision: explicit units, selectable numbers, stable tabular layouts.
- Evidence transparency: provenance and validation status are always visible.
- Original identity: the HSA-UQ mark combines a stress-history trace, plate reference geometry and an amber hot-spot marker.

## Theme tokens

| Token | Light | Dark |
|---|---|---|
| Brand navy | `#17324D` | `#0F293F` |
| Primary accent | `#1F4E79` | `#66A8D8` |
| Secondary accent | `#66B7D2` | `#66B7D2` |
| Amber marker | `#F2B84B` | `#F0B445` |
| Success | `#0F766E` | `#30B7AA` |
| Warning | `#B45309` | `#F0B445` |
| Error | `#B91C1C` | `#F07777` |
| Paper/surface | `#FFFFFF` | `#162431` |
| Application background | `#F4F7FA` | `#0D1724` |
| Border | `#D8E0E8` | `#394D60` |
| Primary text | `#1C2A3A` | `#E8F0F7` |

## Typography

- Interface: Segoe UI on Windows.
- Technical tables and hashes: Consolas.
- Page title: 21 pt / 650.
- Section title: 12 pt / 650.
- Body: 10 pt.
- Labels: 8–9 pt, uppercase where used for metadata.

## Components

- `PageHeader`: title, subtitle, context badge and contextual actions.
- `MetricCard`: label, value and engineering unit.
- `SectionPanel`: titled group with optional explanatory subtitle.
- `BadgeLabel`: provenance and status semantics.
- `PlotWidget`: native engineering plot with scientific axes and vendored-report consistency.

## Spacing and shape

- 8 px base grid.
- Panels use 4 px radii; legacy data surfaces use restrained 2 px radii.
- Shadows are avoided. Separation is provided by borders and background levels.
- Navigation active state uses a 3 px vertical accent and text weight.

## Graph conventions

- Blue/cyan: primary calculated series.
- Teal: successful or reference series.
- Amber: hot-spot marker or threshold.
- Red: critical or invalid state.
- Criticality and provenance must always have text labels as well as color.

## States

- Loading: status text and progress; no invented completion state.
- Empty: explain required input and provide a working action.
- Errors: state what failed, how to correct it and whether data was lost.
- Unavailable FEA/benchmark features: retain honest pending or not-executed labels.
