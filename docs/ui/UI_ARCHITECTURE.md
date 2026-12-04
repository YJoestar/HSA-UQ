# HSA-UQ UI Architecture

The presentation remains Qt 6 Widgets while preserving the domain/application split.

- `MainWindow`: shell, persistent navigation, contextual toolbar and command routing.
- `ProjectModel`: application-state adapter for configuration, dataset, results and history.
- `pages.cpp/.hpp`: implementation-backed workspace screens.
- `widgets.cpp/.hpp`: reusable headers, panels, metrics, badges and tables.
- `theme.cpp/.hpp`: independent light/dark design tokens and stylesheets.
- `plot_widget.cpp/.hpp`: native scientific plot rendering.

Domain mathematics is never called from visual widgets directly. Pages use `ProjectModel`, and `ProjectModel` uses the existing assessment application service.
