# HSA-UQ Design Tokens

Centralised design tokens for the HSA-UQ desktop application. All colours,
typography, spacing and shape values are defined in
`src/gui/theme/ThemeTokens.hpp`, `src/gui/theme/LightTheme.cpp` and
`src/gui/theme/DarkTheme.cpp`. No screen hardcodes presentation values.

## Semantic colour roles

### Surfaces

| Token | Light | Dark | Usage |
|-------|-------|------|-------|
| `windowBackground` | `#F4F6F8` | `#151B22` | Main application background, pages |
| `surface` | `#FFFFFF` | `#1D2630` | Primary surface (panels, cards) |
| `surfaceSecondary` | `#F8FAFC` | `#202B37` | Secondary surface (inputs, hover) |
| `surfaceTertiary` | `#EEF2F6` | `#253140` | Tertiary surface (headers, scrollbars) |
| `surfaceElevated` | `#FFFFFF` | `#253140` | Elevated surface |
| `surfaceSunken` | `#F1F4F7` | `#121820` | Sunken/disabled surface |

### Borders

| Token | Light | Dark | Usage |
|-------|-------|------|-------|
| `border` | `#D9E1E8` | `#394858` | Default component borders |
| `borderStrong` | `#C4D0DB` | `#4A5C6E` | Stronger boundaries |
| `borderControl` | `#79899A` | `#6A7E92` | Control borders (inputs, combo) |
| `divider` | `#E6ECF1` | `#2C3947` | Dividers between sections |

### Text

| Token | Light | Dark | Usage |
|-------|-------|------|-------|
| `textPrimary` | `#17212F` | `#EDF2F7` | Primary body text |
| `textSecondary` | `#526174` | `#B3BFCC` | Secondary labels, captions |
| `textMuted` | `#5F7084` | `#93A2B2` | Muted helper text |
| `textDisabled` | `#8391A1` | `#6F7F90` | Disabled text |
| `textInverse` | `#FFFFFF` | `#151B22` | Text on primary/action backgrounds |

### Actions and selection

| Token | Light | Dark | Usage |
|-------|-------|------|-------|
| `primary` | `#245A7A` | `#2B6594` | Primary button fill |
| `primaryHover` | `#1D4D69` | `#3576AA` | Primary button hover |
| `primaryPressed` | `#163E55` | `#24577F` | Primary button pressed |
| `primarySubtle` | `#E9F1F7` | `#203A4E` | Subtle primary tint |
| `onPrimary` | `#FFFFFF` | `#FFFFFF` | Text on primary fill |
| `actionText` | `#1E506C` | `#8CC5E5` | Links, action text |
| `selection` | `#E6F0F7` | `#29465F` | Selected item background |
| `selectionText` | `#17212F` | `#EDF2F7` | Selected item text |
| `focusRing` | `#2B6C8F` | `#4A9BC8` | Focus indicator |

### Brand and semantic status

| Token | Light | Dark | Usage |
|-------|-------|------|-------|
| `accentTeal` | `#0F766E` | `#65B8AC` | Teal accent, success |
| `accentAmber` | `#C58A32` | `#E3B15C` | Amber accent, hot-spot |
| `hotSpot` | `#C58A32` | `#E3B15C` | Hot-spot marker |
| `success` | `#0F766E` | `#30B7AA` | Success state |
| `successText` | `#0A5B55` | `#1B7A72` | Success text |
| `successSubtle` | `#E7F5F2` | `#123632` | Success background |
| `warning` | `#B26A0C` | `#F0B445` | Warning state |
| `warningText` | `#7A4A08` | `#8A5A10` | Warning text |
| `warningSubtle` | `#FBF1E2` | `#3C2A08` | Warning background |
| `error` | `#B3261E` | `#F07777` | Error state |
| `errorText` | `#8E1E17` | `#9E3A3A` | Error text |
| `errorSubtle` | `#FBE9E8` | `#3A1E1E` | Error background |
| `info` | `#245A7A` | `#2B6594` | Info state |
| `infoText` | `#1E4F6C` | `#6FA8D8` | Info text |
| `infoSubtle` | `#E9F2F8` | `#162A3A` | Info background |
| `pending` | `#8A5A00` | `#C9A22C` | Pending state |
| `pendingText` | `#6B4600` | `#8A6E00` | Pending text |
| `pendingSubtle` | `#FCF3DE` | `#3A3008` | Pending background |
| `synthetic` | `#8A5A10` | `#C9A22C` | Synthetic data badge |
| `syntheticText` | `#6E470B` | `#8A6E00` | Synthetic badge text |
| `syntheticSubtle` | `#FCF1D8` | `#3C3008` | Synthetic badge bg |
| `verified` | `#0F766E` | `#30B7AA` | Verified badge |
| `verifiedText` | `#0A5B55` | `#1B7A72` | Verified badge text |
| `verifiedSubtle` | `#E7F5F2` | `#123632` | Verified badge bg |
| `notValidated` | `#8A4B2A` | `#C9845F` | Not validated badge |
| `notValidatedText` | `#6E3A1F` | `#8A5A3F` | Not validated text |
| `notValidatedSubtle` | `#FBEDE5` | `#3C2A24` | Not validated bg |

### Chrome

| Token | Light | Dark | Usage |
|-------|-------|------|-------|
| `toolbarBackground` | `#FFFFFF` | `#1A232D` | Top toolbar |
| `toolbarBorder` | `#D9E1E8` | `#394858` | Toolbar bottom border |
| `sidebarBackground` | `#F7F9FB` | `#171F28` | Navigation sidebar |
| `sidebarBorder` | `#DDE5EC` | `#394D60` | Sidebar right border |
| `sidebarText` | `#314154` | `#E8F0F7` | Sidebar text |
| `sidebarMuted` | `#58697C` | `#B3BFCC` | Sidebar muted text |
| `sidebarHover` | `#EDF2F7` | `#202B37` | Sidebar hover |
| `sidebarActive` | `#E3EEF6` | `#253140` | Sidebar active |
| `sidebarActiveText` | `#173A52` | `#FFFFFF` | Sidebar active text |
| `statusBackground` | `#F8FAFC` | `#1D2630` | Status bar |
| `statusText` | `#526174` | `#B3BFCC` | Status bar text |
| `menuBarBackground` | `#FFFFFF` | `#1A232D` | Menu bar |
| `menuBackground` | `#FFFFFF` | `#253140` | Menus, dropdown popups |
| `menuSelection` | `#E9F2F8` | `#29465F` | Menu selection |
| `tooltipBackground` | `#17212F` | `#EDF2F7` | Tooltips |
| `tooltipText` | `#F4F7FA` | `#17212F` | Tooltip text |

### Data visualisation

| Token | Light | Dark | Usage |
|-------|-------|------|-------|
| `chartBackground` | `#FFFFFF` | `#1D2630` | Chart plot background |
| `chartGrid` | `#E4EBF1` | `#2C3947` | Chart grid lines |
| `chartAxis` | `#788796` | `#6A7E92` | Chart axis lines |
| `chartText` | `#17212F` | `#EDF2F7` | Chart labels |
| `chartSeries1` | `#245A7A` | `#2B6594` | Primary series |
| `chartSeries2` | `#0F766E` | `#65B8AC` | Teal series |
| `chartSeries3` | `#B87F28` | `#E3B15C` | Amber series |
| `chartSeries4` | `#6B5CA5` | `#8FA8D8` | Purple series |
| `chartSeriesMuted` | `#8A98A8` | `#6A7E92` | Muted series |
| `legendBackground` | `#FFFFFFEB` | `#1D2630DE` | Legend background |

## Typography

All sizes are Qt points. Windows DPI scaling (100/125/150 %) is applied
automatically by Qt.

| Token | Size | Weight | Usage |
|-------|------|--------|-------|
| `bodyPt` | 11 pt | 400 (normal) | Body text |
| `densePt` | 10 pt | 400 (normal) | Dense table text |
| `secondaryPt` | 10.5 pt | 400 (normal) | Secondary labels |
| `pageTitlePt` | 24 pt | 700 (bold) | Major page titles |
| `sectionTitlePt` | 15 pt | 650 (medium) | Section headings |
| `metricValuePt` | 22 pt | 650 (medium) | Large metric values |
| `metricLabelPt` | 10 pt | 600 (semi-bold) | Metric labels |
| `badgePt` | 8.5 pt | 650 (medium) | Status badges |
| `navPt` | 10 pt | 500 (medium) | Navigation items |
| `navGroupPt` | 8.5 pt | 600 (semi-bold) | Navigation group labels |

Font stack: `Segoe UI Variable Text`, `Segoe UI`, `Noto Sans`, `Arial`.

## Spacing

Based on a 4 px grid.

| Token | Value | Usage |
|-------|-------|-------|
| `pageMarginX` | 30 px | Page horizontal margins |
| `pageMarginTop` | 24 px | Page top margin |
| `pageMarginBottom` | 32 px | Page bottom margin |
| `sectionGap` | 16 px | Gap between sections |
| `cardGap` | 12 px | Gap between cards |
| `cardPadding` | 16 px | Card inner padding |
| `controlHeight` | 32 px | Standard control height |
| `navItemHeight` | 38 px | Navigation item height |
| `toolbarHeight` | 56 px | Top toolbar height |
| `sidebarWidth` | 256 px | Expanded sidebar width |
| `sidebarCollapsedWidth` | 76 px | Collapsed sidebar width |

## Shape

| Token | Value | Usage |
|-------|-------|-------|
| `radiusSmall` | 4 px | Small corners (badges, inputs) |
| `radiusMedium` | 6 px | Medium corners (panels, cards) |
| `radiusLarge` | 10 px | Large corners (dialogs) |

## Contrast

All normal text meets WCAG 2.2 AA (4.5:1). Large text and component
boundaries meet 3:1. Disabled controls are exempt under WCAG 2.2.

See `docs/ui/redesign/contrast-report.txt` for the full WCAG audit.
