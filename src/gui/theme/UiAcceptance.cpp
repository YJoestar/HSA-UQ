#include "gui/theme/UiAcceptance.hpp"

#include "gui/theme/ContrastValidator.hpp"
#include "gui/theme/ThemeManager.hpp"

#include <QAbstractItemView>
#include <QComboBox>
#include <QFile>
#include <QMenu>
#include <QPalette>
#include <QRegularExpression>
#include <QStringList>
#include <QTextStream>

namespace hsa::gui {
namespace {

class Checks {
public:
    void add(const QString& name, bool passed, const QString& detail = QString()) {
        ++total_;
        if (!passed) ++failed_;
        report_ += QStringLiteral("- ") +
                   (passed ? QStringLiteral("PASS") : QStringLiteral("FAIL")) + " " + name;
        if (!detail.isEmpty()) report_ += QStringLiteral(" (") + detail + QStringLiteral(")");
        report_ += QLatin1Char('\n');
    }

    [[nodiscard]] const QString& report() const { return report_; }
    [[nodiscard]] int total() const { return total_; }
    [[nodiscard]] int failed() const { return failed_; }

private:
    QString report_;
    int total_{0};
    int failed_{0};
};

QString hex(const QColor& color) {
    return color.name(QColor::HexRgb).toUpper();
}

void checkTheme(Checks& checks, ThemeMode mode) {
    const QString name = themeDisplayName(mode);
    const Palette& p = ThemeManager::instance().palette();

    const QString style = ThemeManager::instance().styleSheet(mode);
    static const QRegularExpression unresolved(QStringLiteral("\\$[A-Za-z]"));
    const bool tokensResolved = !style.contains(unresolved);
    checks.add(name + QStringLiteral(" style sheet has no unresolved tokens"), tokensResolved,
               tokensResolved ? QStringLiteral("all tokens substituted")
                              : QStringLiteral("found a literal $token"));

    const QStringList requiredSelectors{
        QStringLiteral("QComboBox QAbstractItemView"),
        QStringLiteral("QComboBox::drop-down"),
        QStringLiteral("QComboBox::down-arrow"),
        QStringLiteral("QMenu"),
        QStringLiteral("QMenuBar"),
        QStringLiteral("QToolTip"),
        QStringLiteral("QStatusBar"),
        QStringLiteral("QCalendarWidget"),
        QStringLiteral("QSpinBox"),
        QStringLiteral("QListView"),
        QStringLiteral("QTableView"),
    };
    QStringList missing;
    for (const QString& selector : requiredSelectors) {
        if (!style.contains(selector)) missing << selector;
    }
    checks.add(name + QStringLiteral(" style sheet covers popup and control selectors"),
               missing.isEmpty(),
               missing.isEmpty() ? QStringLiteral("%1 selectors").arg(requiredSelectors.size())
                                 : QStringLiteral("missing %1").arg(missing.join(", ")));

    const QPalette qtPalette = ThemeManager::instance().buildQtPalette(mode);
    const bool windowOk =
        qtPalette.color(QPalette::Active, QPalette::Window) == p.windowBackground;
    const bool textOk = qtPalette.color(QPalette::Active, QPalette::Text) == p.textPrimary;
    const bool disabledOk =
        qtPalette.color(QPalette::Disabled, QPalette::Text) == p.textDisabled;
    const bool inactiveOk =
        qtPalette.color(QPalette::Inactive, QPalette::Text) == p.textPrimary;
    const bool highlightOk =
        qtPalette.color(QPalette::Active, QPalette::Highlight) == p.selection;
    checks.add(name + QStringLiteral(" palette active/inactive/disabled groups coherent"),
               windowOk && textOk && disabledOk && inactiveOk && highlightOk,
               QStringLiteral("window=%1 text=%2 disabled=%3 highlight=%4")
                   .arg(hex(qtPalette.color(QPalette::Active, QPalette::Window)),
                        hex(qtPalette.color(QPalette::Active, QPalette::Text)),
                        hex(qtPalette.color(QPalette::Disabled, QPalette::Text)),
                        hex(qtPalette.color(QPalette::Active, QPalette::Highlight))));

    const double bodyContrast = contrastRatio(p.textPrimary, p.surface);
    checks.add(name + QStringLiteral(" body text contrast"), bodyContrast >= 4.5,
               QStringLiteral("%1:1").arg(QString::number(bodyContrast, 'f', 2)));

    QComboBox combo;
    combo.setObjectName(QStringLiteral("uiAcceptanceCombo"));
    combo.addItems({QStringLiteral("Analytical"), QStringLiteral("Synthetic"),
                    QStringLiteral("Experimental")});
    combo.setCurrentIndex(1);
    combo.ensurePolished();
    QAbstractItemView* view = combo.view();
    if (view != nullptr) {
        ThemeManager::instance().configurePopupWidgets();
        view->ensurePolished();
    }
    const bool comboViewOk =
        view != nullptr && view->palette().color(QPalette::Text) == p.textPrimary &&
        view->palette().color(QPalette::Base).isValid() &&
        combo.currentText() == QStringLiteral("Synthetic");
    checks.add(name + QStringLiteral(" combo popup view uses readable palette"), comboViewOk,
               view == nullptr
                   ? QStringLiteral("no popup view")
                   : QStringLiteral("base=%1 text=%2 selected=%3")
                         .arg(hex(view->palette().color(QPalette::Base)),
                              hex(view->palette().color(QPalette::Text)),
                              combo.currentText()));

    const double popupContrast = contrastRatio(p.textPrimary, p.menuBackground);
    checks.add(name + QStringLiteral(" popup text contrast"), popupContrast >= 4.5,
               QStringLiteral("%1:1").arg(QString::number(popupContrast, 'f', 2)));

    QMenu menu;
    menu.addAction(QStringLiteral("Open Project..."));
    menu.addAction(QStringLiteral("Save Project As..."));
    menu.addSeparator();
    menu.ensurePolished();
    const bool menuOk = menu.palette().color(QPalette::Text) == p.textPrimary &&
                        menu.palette().color(QPalette::Base).isValid();
    checks.add(name + QStringLiteral(" menu palette"), menuOk,
               QStringLiteral("base=%1 text=%2")
                   .arg(hex(menu.palette().color(QPalette::Base)),
                        hex(menu.palette().color(QPalette::Text))));

    const QStringList assets{
        QStringLiteral(":/resources/icons/ui/chevron-down-light.svg"),
        QStringLiteral(":/resources/icons/ui/chevron-down-dark.svg"),
        QStringLiteral(":/resources/icons/ui/chevron-up-light.svg"),
        QStringLiteral(":/resources/icons/ui/chevron-up-dark.svg"),
        QStringLiteral(":/resources/icons/ui/check.svg"),
        QStringLiteral(":/resources/icons/ui/radio-dot.svg"),
        QStringLiteral(":/resources/icons/ui/menu-check-light.svg"),
        QStringLiteral(":/resources/icons/ui/menu-check-dark.svg"),
    };
    QStringList missingAssets;
    for (const QString& asset : assets) {
        if (!QFile::exists(asset)) missingAssets << asset;
    }
    checks.add(name + QStringLiteral(" packaged popup assets present"), missingAssets.isEmpty(),
               missingAssets.isEmpty() ? QStringLiteral("%1 assets").arg(assets.size())
                                       : missingAssets.join(", "));

    int failingContrast = 0;
    const auto contrast = contrastChecks(mode);
    for (const auto& check : contrast) {
        if (!check.passes()) ++failingContrast;
    }
    checks.add(name + QStringLiteral(" WCAG contrast audit"), failingContrast == 0,
               QStringLiteral("%1 checks, %2 failing")
                   .arg(contrast.size())
                   .arg(failingContrast));
}

} // namespace

UiAcceptanceResult runUiAcceptance() {
    Checks checks;

    // Keep the report header separate from the per-check stream above.
    QString header = QStringLiteral("HSA-UQ UI acceptance self-test\n");
    header += QStringLiteral("Theme manager runtime, palette, popup and contrast checks.\n\n");

    for (ThemeMode mode : {ThemeMode::Light, ThemeMode::Dark}) {
        ThemeManager::instance().apply(mode, false);
        checkTheme(checks, mode);
    }

    QString report = header + checks.report();
    QTextStream summary(&report);
    summary << "\n**Summary:** " << checks.total() << " checks, " << checks.failed()
            << " failures.\n";

    return UiAcceptanceResult{report, checks.failed() == 0};
}

bool writeUiAcceptanceReport(const QString& path) {
    const UiAcceptanceResult result = runUiAcceptance();
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return false;
    QTextStream stream(&file);
    stream << result.report;
    return result.passed;
}

} // namespace hsa::gui
