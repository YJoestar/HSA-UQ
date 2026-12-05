#pragma once

#include "gui/theme/ThemeTokens.hpp"

#include <QColor>
#include <QString>
#include <QVector>

namespace hsa::gui {

struct ContrastCheck {
    QString name;
    QColor foreground;
    QColor background;
    double ratio{0.0};
    double required{4.5};
    bool informational{false};

    [[nodiscard]] bool passes() const {
        return informational || ratio + 0.005 >= required;
    }
};

[[nodiscard]] double relativeLuminance(const QColor& color);
[[nodiscard]] double contrastRatio(const QColor& foreground, const QColor& background);

[[nodiscard]] QVector<ContrastCheck> contrastChecks(ThemeMode mode);
[[nodiscard]] QString contrastReport(ThemeMode mode);
[[nodiscard]] QString contrastReport();

// Writes the combined light/dark report to path. Returns false when the file
// cannot be opened.
bool writeContrastReport(const QString& path);

} // namespace hsa::gui
