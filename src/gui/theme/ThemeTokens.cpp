#include "gui/theme/ThemeTokens.hpp"

namespace hsa::gui {

const ThemeMetrics& metrics() {
    static const ThemeMetrics value{};
    return value;
}

int space(int units) {
    return units * 4;
}

QString themeDisplayName(ThemeMode mode) {
    return mode == ThemeMode::Dark ? QStringLiteral("Dark") : QStringLiteral("Light");
}

QString themeSettingsValue(ThemeMode mode) {
    return mode == ThemeMode::Dark ? QStringLiteral("dark") : QStringLiteral("light");
}

} // namespace hsa::gui
