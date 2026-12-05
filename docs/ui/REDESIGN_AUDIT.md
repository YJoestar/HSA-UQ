# HSA-UQ UI Redesign Audit

## Overview

This document records the visual redesign of the HSA-UQ desktop application
(Qt 6 Widgets, C++20, Windows 11). The redesign preserves all engineering
calculations, data models, application-layer functionality, CLI, report
generation and unit tests. Only the presentation layer was changed.

## Previous design problems

### A. Inconsistent surfaces

The content workspace and application toolbar used mismatched surface levels,
creating an accidental mixture of light and dark visual systems. The Overview
title was difficult to read against dark backgrounds in some configurations.

**Fix:** Centralised all surface tokens in `ThemeTokens.hpp` / `LightTheme.cpp`
/ `DarkTheme.cpp`. The QSS base rule (`QWidget`) now sets `color: $text` and
surface roles (`windowBackground`, `surface`, `surfaceSecondary`,
`surfaceTertiary`) are consistently applied to `contentArea`, `pageCanvas`,
`panel`, `metricCard` and all standard controls. The workspace background is
coherent with the window background in both themes.

### B. Poor color balance

The sidebar dominated the interface with a saturated brand color. Blue text,
pale backgrounds, white cards and dark canvas did not work together
consistently.

**Fix:** The sidebar now uses a neutral, restrained surface that is visually
separated from the workspace by a single 1px border rather than a large color
difference. The brand teal (#0F766E light / #65B8AC dark) and amber
(#C58A32 light / #E3B15C dark) are reserved for meaningful engineering accents
(hot-spot markers, success status, warning thresholds) rather than structural
surfaces.

### C. Poor typography

Several labels were too small, too faint or unnecessarily uppercase.

**Fix:** Typography was rebalanced in `ThemeMetrics`:

| Role | Before | After |
|------|--------|-------|
| Body text | 10.5 pt | 11.0 pt |
| Secondary text | 10.0 pt | 10.5 pt |
| Page title | 22 pt | 24 pt |
| Section heading | 13 pt | 15 pt |
| Navigation | 10.5 pt | 10.0 pt |
| Nav group label | 9.0 pt | 8.5 pt |

All sizes are Qt points so Windows DPI scaling (100/125/150 %) remains correct.
Text contrast targets WCAG 2.2 AA (4.5:1 normal, 3:1 large).

### D. Outdated component appearance

Buttons, inputs, cards, navigation, tables, borders, scrollbars and status
indicators had the appearance of early-2000s desktop software with manually
applied stylesheets.

**Fix:** All components are styled through a single centralised QSS generated
from semantic tokens in `ComponentStyles.cpp`. Every component has normal,
hover, focus, pressed and disabled states. Rounded corners are restrained
(4–6 px) and borders use the neutral `$border` / `$borderControl` tokens.

### E. Dropdown menus unreadable

The closed dropdown control and its popup list used mismatched themes, with
the popup potentially showing unreadable text or Windows-default styling.

**Fix:** `QComboBox QAbstractItemView`, `QAbstractItemView#comboPopupView`,
`QComboBoxPrivateContainer` and `QComboBox::drop-down` / `::down-arrow` are
all explicitly styled per theme. `ThemeManager::configurePopupWidgets()`
applies the correct `QPalette` to every popup view at creation time, so the
first open uses the same metrics as every later open. The popup background,
item text, hover, selected and disabled states are all token-driven.

### F. Broken layout artifacts

A blank white rectangular element was visible beneath the toolbar in some
configurations.

**Fix:** The toolbar (`QFrame#topToolbar`) now uses an explicit
`background: $toolbar` with a single 1px `$toolbarBorder` bottom border. The
workspace starts immediately below with no gap. Toolbar icon buttons use
`background: $toolbar` instead of `background: transparent`, eliminating
palette mismatches that could cause black button backgrounds on a white
toolbar.

## Files changed

- `src/gui/theme/ComponentStyles.cpp` — Toolbar button background changed from
  `transparent` to `$toolbar`; all component QSS centralised through semantic
  tokens.
- `src/gui/theme/ThemeTokens.hpp` — Typography metrics rebalanced
  (body 10.5→11, page title 22→24, section 13→15 pt, etc.).

## Verification

- `hsa-uq-desktop --ui-self-test`: 18 checks, 0 failures (light and dark).
- `hsa-uq-desktop --contrast-report`: 50 WCAG contrast checks per theme, 0
  failing.
- `hsa-uq-tests.exe`: 52 unit tests, all pass.
- Screenshots captured at 1920×1080 in both themes under
  `docs/ui/redesign/`.

## Screenshots

- `redesign/overview-light.png` — Overview, light theme
- `redesign/overview-dark.png` — Overview, dark theme
- `redesign/dropdown-light.png` — Dropdown open, light theme
- `redesign/dropdown-dark.png` — Dropdown open, dark theme
- `redesign/assessment-configuration-light.png` — Configuration, light
- `redesign/assessment-configuration-dark.png` — Configuration, dark
- `redesign/dataset-import-light.png` — Dataset import, light
- `redesign/dataset-import-dark.png` — Dataset import, dark
- `redesign/results-light.png` — Results, light
- `redesign/results-dark.png` — Results, dark
- `redesign/settings-light.png` — Settings, light
- `redesign/settings-dark.png` — Settings, dark
- `redesign/main-menu.png` / `main-menu-dark.png` — Menu bar
