# HSA-UQ Design System

## Brand principles

- Industrial reliability: neutral surfaces, restrained borders and predictable spacing.
- Scientific precision: explicit units, selectable numbers, stable tabular layouts.
- Evidence transparency: provenance and validation status are always visible.
- Original identity: the HSA-UQ mark combines a stress-history trace, plate reference geometry and an amber hot-spot marker.

## Theme tokens

See `docs/ui/DESIGN_TOKENS.md` for the complete token reference. All colours,
typography, spacing and shape values are centralised in
`src/gui/theme/ThemeTokens.hpp`, `LightTheme.cpp` and `DarkTheme.cpp`.

Brand accents are used only for meaningful engineering semantics:

| Role | Light | Dark | Usage |
|------|-------|------|-------|
| Primary action | `#245A7A` | `#2B6594` | Primary buttons, active states |
| Accent teal | `#0F766E` | `#65B8AC` | Success, verified |
| Hot-spot amber | `#C58A32` | `#E3B15C` | Hot-spot markers, warnings |

## Typography

All sizes are Qt points. Windows DPI scaling (100/125/150 %) is automatic.

| Role | Size | Weight | Usage |
|------|------|--------|-------|
| Body text | 11 pt | 400 | Body text |
| Secondary text | 10.5 pt | 400 | Secondary labels |
| Page title | 24 pt | 700 | Major page titles |
| Section heading | 15 pt | 650 | Section headings |
| Metric value | 22 pt | 650 | Large metric values |
| Metric label | 10 pt | 600 | Metric labels |
| Badge | 8.5 pt | 650 | Status badges |
| Navigation | 10 pt | 500 | Navigation items |
| Nav group | 8.5 pt | 600 | Navigation group labels |

Font stack: `Segoe UI Variable Text`, `Segoe UI`, `Noto Sans`, `Arial`.

## Components

- `PageHeader`: title, subtitle, context badge and contextual actions.
- `MetricCard`: label, value and engineering unit.
- `SectionPanel`: titled group with optional explanatory subtitle.
- `BadgeLabel`: provenance and status semantics.
- `PlotWidget`: native engineering plot with scientific axes and vendored-report consistency.

## Spacing and shape

Based on a 4 px grid.

| Token | Value | Usage |
|-------|-------|-------|
| Page margins | 30 px horizontal / 24 px top / 32 px bottom | Page whitespace |
| Section gap | 16 px | Gap between sections |
| Card gap | 12 px | Gap between cards |
| Card padding | 16 px | Card inner padding |
| Control height | 32 px | Standard control height |
| Nav item height | 38 px | Navigation item height |
| Toolbar height | 56 px | Top toolbar height |
| Sidebar width | 256 px | Expanded sidebar |
| Sidebar collapsed | 76 px | Collapsed sidebar |

| Token | Value | Usage |
|-------|-------|-------|
| radiusSmall | 4 px | Badges, inputs |
| radiusMedium | 6 px | Panels, cards |
| radiusLarge | 10 px | Dialogs |

Shadows are avoided. Separation is provided by borders and background levels.

## Graph conventions

- Blue/cyan (`#245A7A` / `#2B6594`): primary calculated series.
- Teal (`#0F766E` / `#65B8AC`): successful or reference series.
- Amber (`#C58A32` / `#E3B15C`): hot-spot marker or threshold.
- Red (`#B3261E` / `#F07777`): critical or invalid state.
- Criticality and provenance must always have text labels as well as color.

## States

- Loading: status text and progress; no invented completion state.
- Empty: explain required input and provide a working action.
- Errors: state what failed, how to correct it and whether data was lost.
- Unavailable FEA/benchmark features: retain honest pending or not-executed labels.
