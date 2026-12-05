#pragma once

#include "gui/theme/ThemeTokens.hpp"

#include <QFont>
#include <QString>

namespace hsa::gui {

// Compatibility facade kept so pages, charts and widgets can keep asking for
// palette() and styleSheet(). The actual ownership lives in ThemeManager and
// the token definitions in gui/theme/.
const Palette& palette();
QString styleSheet();
QString styleSheet(ThemeMode mode);
ThemeMode currentTheme();
void setTheme(ThemeMode mode);
void setLanguage(const QString& languageCode);
QString currentLanguage();
QFont baseFont(int pointSize = 10, bool bold = false);

} // namespace hsa::gui
