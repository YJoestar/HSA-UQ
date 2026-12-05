#include "gui/theme/ContrastValidator.hpp"

#include <QDateTime>
#include <QFile>
#include <QTextStream>

#include <algorithm>
#include <cmath>

namespace hsa::gui {
namespace {

double channel(double value) {
    return value <= 0.03928 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4);
}

QString hex(const QColor& color) {
    return color.name(QColor::HexRgb).toUpper();
}

QString fixed(double value) {
    return QString::number(value, 'f', 2);
}

class Collector {
public:
    explicit Collector(ThemeMode mode)
        : mode_(mode), p_(mode == ThemeMode::Dark ? makeDarkPalette() : makeLightPalette()) {}

    void add(const QString& name, const QColor& foreground, const QColor& background,
             double required = 4.5, bool informational = false) {
        ContrastCheck check;
        check.name = name;
        check.foreground = foreground;
        check.background = background;
        check.ratio = contrastRatio(foreground, background);
        check.required = required;
        check.informational = informational;
        checks_.push_back(check);
    }

    [[nodiscard]] const QVector<ContrastCheck>& checks() const { return checks_; }
    [[nodiscard]] const Palette& palette() const { return p_; }
    [[nodiscard]] ThemeMode mode() const { return mode_; }

    void collect() {
        // Primary reading surfaces.
        add(QStringLiteral("Primary text on surface"), p_.textPrimary, p_.surface);
        add(QStringLiteral("Primary text on window"), p_.textPrimary, p_.windowBackground);
        add(QStringLiteral("Primary text on secondary surface"), p_.textPrimary,
            p_.surfaceSecondary);
        add(QStringLiteral("Primary text on tertiary surface"), p_.textPrimary,
            p_.surfaceTertiary);
        add(QStringLiteral("Secondary text on surface"), p_.textSecondary, p_.surface);
        add(QStringLiteral("Secondary text on window"), p_.textSecondary, p_.windowBackground);
        add(QStringLiteral("Secondary text on tertiary surface"), p_.textSecondary,
            p_.surfaceTertiary);
        add(QStringLiteral("Muted text on surface"), p_.textMuted, p_.surface);
        add(QStringLiteral("Muted text on window"), p_.textMuted, p_.windowBackground);
        add(QStringLiteral("Muted text on secondary surface"), p_.textMuted,
            p_.surfaceSecondary);
        add(QStringLiteral("Disabled text on surface (exempt)"), p_.textDisabled, p_.surface,
            4.5, true);

        // Actions, selection and focus.
        add(QStringLiteral("Primary button label"), p_.onPrimary, p_.primary);
        add(QStringLiteral("Primary button hover label"), p_.onPrimary, p_.primaryHover);
        add(QStringLiteral("Primary button pressed label"), p_.onPrimary, p_.primaryPressed);
        add(QStringLiteral("Link / action text"), p_.actionText, p_.surface);
        add(QStringLiteral("Selected item text"), p_.selectionText, p_.selection);
        add(QStringLiteral("Selection border vs surface"), p_.actionText, p_.surface, 3.0);
        add(QStringLiteral("Focus ring vs surface"), p_.focusRing, p_.surface, 3.0);
        add(QStringLiteral("Control border vs surface"), p_.borderControl, p_.surface, 3.0);
        add(QStringLiteral("Control border vs window"), p_.borderControl, p_.windowBackground,
            3.0);

        // Chrome.
        add(QStringLiteral("Sidebar text"), p_.sidebarText, p_.sidebarBackground);
        add(QStringLiteral("Sidebar muted text"), p_.sidebarMuted, p_.sidebarBackground);
        add(QStringLiteral("Sidebar active text"), p_.sidebarActiveText, p_.sidebarActive);
        add(QStringLiteral("Breadcrumb text"), p_.textSecondary, p_.toolbarBackground);
        add(QStringLiteral("Status bar text"), p_.statusText, p_.statusBackground);
        add(QStringLiteral("Toolbar caption"), p_.textMuted, p_.toolbarBackground);

        // Menus and popups: every state of the dropdown.
        add(QStringLiteral("Dropdown closed text"), p_.textPrimary, p_.surface);
        add(QStringLiteral("Dropdown popup background text"), p_.textPrimary, p_.menuBackground);
        add(QStringLiteral("Dropdown hovered item"), p_.textPrimary, p_.menuSelection);
        add(QStringLiteral("Dropdown selected item"), p_.selectionText, p_.selection);
        add(QStringLiteral("Dropdown popup border vs window"), p_.borderControl,
            p_.windowBackground, 3.0);
        add(QStringLiteral("Menu item text"), p_.textPrimary, p_.menuBackground);
        add(QStringLiteral("Menu selected item"), p_.textPrimary, p_.menuSelection);
        add(QStringLiteral("Menu disabled item (exempt)"), p_.textDisabled, p_.menuBackground,
            4.5, true);
        add(QStringLiteral("Tooltip text"), p_.tooltipText, p_.tooltipBackground);

        // Evidence badges and notes.
        add(QStringLiteral("Success badge text"), p_.successText, p_.successSubtle);
        add(QStringLiteral("Warning badge text"), p_.warningText, p_.warningSubtle);
        add(QStringLiteral("Error badge text"), p_.errorText, p_.errorSubtle);
        add(QStringLiteral("Info badge text"), p_.infoText, p_.infoSubtle);
        add(QStringLiteral("Synthetic badge text"), p_.syntheticText, p_.syntheticSubtle);
        add(QStringLiteral("Pending badge text"), p_.pendingText, p_.pendingSubtle);
        add(QStringLiteral("Not-validated badge text"), p_.notValidatedText,
            p_.notValidatedSubtle);

        // Data views and charts.
        add(QStringLiteral("Table header text"), p_.textSecondary, p_.surfaceTertiary);
        add(QStringLiteral("Table body text"), p_.textPrimary, p_.surface);
        add(QStringLiteral("Chart label text"), p_.chartText, p_.chartBackground);
        add(QStringLiteral("Chart axis line vs plot"), p_.chartAxis, p_.chartBackground, 3.0);
        add(QStringLiteral("Chart series 1 vs plot"), p_.chartSeries1, p_.chartBackground, 3.0);
        add(QStringLiteral("Chart series 2 vs plot"), p_.chartSeries2, p_.chartBackground, 3.0);
        add(QStringLiteral("Chart series 3 vs plot"), p_.chartSeries3, p_.chartBackground, 3.0);
        add(QStringLiteral("Chart series 4 vs plot"), p_.chartSeries4, p_.chartBackground, 3.0);
    }

private:
    ThemeMode mode_;
    Palette p_;
    QVector<ContrastCheck> checks_;
};

} // namespace

double relativeLuminance(const QColor& color) {
    return 0.2126 * channel(color.redF()) + 0.7152 * channel(color.greenF()) +
           0.0722 * channel(color.blueF());
}

double contrastRatio(const QColor& foreground, const QColor& background) {
    const double first = relativeLuminance(foreground);
    const double second = relativeLuminance(background);
    const double lighter = std::max(first, second);
    const double darker = std::min(first, second);
    return (lighter + 0.05) / (darker + 0.05);
}

QVector<ContrastCheck> contrastChecks(ThemeMode mode) {
    Collector collector(mode);
    collector.collect();
    return collector.checks();
}

QString contrastReport(ThemeMode mode) {
    Collector collector(mode);
    collector.collect();
    const auto& checks = collector.checks();

    int passed = 0;
    int informational = 0;
    for (const auto& check : checks) {
        if (check.informational) {
            ++informational;
        } else if (check.passes()) {
            ++passed;
        }
    }

    QString text;
    QTextStream out(&text);
    out << "### " << themeDisplayName(mode) << " theme\n\n";
    out << "| Check | Foreground | Background | Ratio | Required | Result |\n";
    out << "| --- | --- | --- | ---: | ---: | --- |\n";
    for (const auto& check : checks) {
        const QString result = check.informational
                                   ? QStringLiteral("n/a (disabled)")
                                   : (check.passes() ? QStringLiteral("PASS")
                                                     : QStringLiteral("**FAIL**"));
        out << "| " << check.name << " | `" << hex(check.foreground) << "` | `"
            << hex(check.background) << "` | " << fixed(check.ratio) << " | "
            << fixed(check.required) << " | " << result << " |\n";
    }
    out << "\n**Summary:** " << passed << " passing, "
        << (checks.size() - passed - informational) << " failing, " << informational
        << " exempt (disabled controls).\n";
    return text;
}

QString contrastReport() {
    QString text;
    QTextStream out(&text);
    out << "# HSA-UQ WCAG 2.2 AA Contrast Report\n\n";
    out << "Generated: " << QDateTime::currentDateTime().toString(Qt::ISODate) << "\n\n";
    out << "Tokens are defined in `src/gui/theme/LightTheme.cpp` and "
           "`src/gui/theme/DarkTheme.cpp`. "
           "Normal text targets 4.5:1, large text and component boundaries target "
           "3.0:1. Disabled controls are reported for transparency but are exempt "
           "under WCAG 2.2.\n\n";
    out << contrastReport(ThemeMode::Light) << "\n\n";
    out << contrastReport(ThemeMode::Dark);
    return text;
}

bool writeContrastReport(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return false;
    QTextStream stream(&file);
    stream << contrastReport();
    return true;
}

} // namespace hsa::gui
