#pragma once

#include <QColor>
#include <QFont>
#include <QString>

namespace hsa::gui {

enum class ThemeMode {
    Light,
    Dark,
};

struct Palette {
    QColor ink{0x1c, 0x2a, 0x3a};
    QColor muted{0x5b, 0x6b, 0x7c};
    QColor line{0xd8, 0xe0, 0xe8};
    QColor paper{0xff, 0xff, 0xff};
    QColor wash{0xf4, 0xf7, 0xfa};
    QColor navy{0x1f, 0x4e, 0x79};
    QColor navyDark{0x17, 0x32, 0x4d};
    QColor teal{0x0f, 0x76, 0x6e};
    QColor amber{0xb4, 0x53, 0x09};
    QColor red{0xb9, 0x1c, 0x1c};
    QColor green{0x16, 0x65, 0x34};
    QColor softBlue{0xdb, 0xe4, 0xf0};
};

const Palette& palette();
QString styleSheet();
QString styleSheet(ThemeMode mode);
ThemeMode currentTheme();
void setTheme(ThemeMode mode);
void setLanguage(const QString& languageCode);
QString currentLanguage();
QFont baseFont(int pointSize = 10, bool bold = false);

} // namespace hsa::gui
