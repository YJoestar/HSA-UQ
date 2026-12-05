# HSA-UQ Theme Architecture

## Directory layout

```
src/gui/theme/
├── ThemeTokens.hpp          # Palette struct, ThemeMetrics, token declarations
├── ThemeTokens.cpp          # makeLightPalette(), makeDarkPalette(), metrics()
├── LightTheme.cpp           # Light theme palette values
├── DarkTheme.cpp            # Dark theme palette values
├── ComponentStyles.cpp      # QSS generated from semantic tokens
├── ThemeManager.hpp         # ThemeManager singleton
├── ThemeManager.cpp         # Theme application, palette, popup configuration
├── ContrastValidator.cpp    # WCAG 2.2 contrast checking
├── ContrastValidator.hpp    # ContrastCheck struct, report generation
├── UiAcceptance.hpp         # UiAcceptanceResult struct
└── UiAcceptance.cpp         # Runtime UI acceptance self-test
```

## Dependency direction

The domain layer (`hsa::` namespace) has no dependency on Qt or the GUI. The
presentation layer (`hsa::gui::` namespace) depends on:

- Qt 6 Widgets, Gui, Core
- Domain types via `hsa::` (assessment results, configuration, etc.)
- `nlohmann/json` for configuration serialization

The theme system itself is standalone — it does not depend on any page or
widget implementation. Pages request colors through `hsa::gui::palette()`
and stylesheets through `hsa::gui::styleSheet()`.

## ThemeManager

`ThemeManager` is a singleton that owns:

1. The active `Palette` and `ThemeMetrics`
2. The `QApplication` palette (set via `qApp->setPalette()`)
3. The `QApplication` stylesheet (set via `qApp->setStyleSheet()`)
4. Popup widget configuration (`configurePopupWidgets()`)

Theme switching is runtime — calling `ThemeManager::instance().apply(mode)`
re-applies the palette, stylesheet and all popup widgets without restarting.

## Palette construction

`buildQtPalette(mode)` fills `QPalette` for Active, Inactive and Disabled
groups with Window, WindowText, Base, Text, Button, ButtonText, Highlight,
HighlightedText, ToolTipBase, ToolTipText, PlaceholderText and Link roles.
This ensures standard Qt widgets (QLineEdit, QPushButton, QComboBox, etc.)
use theme-aware colors even where QSS is not applied.

## Popup configuration

`configurePopupWidgets()` iterates all `QComboBox` popup views and applies a
theme-matched `QPalette` (Window/Base/Text/Hightlight) plus
`setAutoFillBackground(true)`. This ensures the first popup open uses the
correct item height and colors, avoiding a flash of unstyled content.

## Stylesheet generation

`buildComponentStyleSheet()` builds the complete QSS from a template with
token placeholders (`$window`, `$text`, `$primary`, etc.). Tokens are
substituted longest-first to prevent partial matches (e.g. `$text` would
corrupt `$textSecondary` if substituted first).

The QSS covers:
- Base surfaces (QWidget, QMainWindow, QDialog, content areas)
- Application chrome (menu bar, toolbar, status bar)
- Navigation (sidebar, nav buttons, group labels)
- Typography (page titles, section titles, badges, labels)
- Content containers (panels, metric cards, separators)
- Badges (all semantic kinds)
- Buttons (default, primary, ghost, tertiary, danger, compact)
- Inputs (line edits, text edits, combo boxes, spin boxes, date/time)
- Data views (tables, trees, lists, headers)
- Tabs, grouping, progress, sliders
- Splitters, docks, scrollbars
- Menus, calendars, message boxes

## Runtime preferences

Theme and language preferences are persisted in `QSettings` under
`appearance/theme` and `appearance/language`. On startup, the persisted
theme is applied (or a `--theme` command-line override).
