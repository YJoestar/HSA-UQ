#pragma once

#include <QString>

namespace hsa::gui {

struct UiAcceptanceResult {
    QString report;
    bool passed{false};
};

// Non-interactive verification of the presentation layer. It exercises the
// same ThemeManager path the desktop app uses, checks that QSS token
// substitution is complete, validates every QPalette group, verifies popup
// palettes for combo boxes and menus, confirms the packaged arrow/check assets
// exist, and re-runs the WCAG contrast audit for both themes.
[[nodiscard]] UiAcceptanceResult runUiAcceptance();

// Writes the report to path. Returns false when the file cannot be opened.
bool writeUiAcceptanceReport(const QString& path);

} // namespace hsa::gui
