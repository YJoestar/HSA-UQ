#include "gui/main_window.hpp"
#include "gui/theme.hpp"
#include "gui/theme/ContrastValidator.hpp"
#include "gui/theme/ThemeManager.hpp"
#include "gui/theme/UiAcceptance.hpp"
#include "hsa/version.hpp"

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QIcon>
#include <QSettings>
#include <QStyle>
#include <QStyleFactory>
#include <QTextStream>
#include <QTimer>

int main(int argc, char* argv[]) {
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);

    QApplication application(argc, argv);
    QApplication::setApplicationName(QStringLiteral("HSA-UQ"));
    QApplication::setApplicationDisplayName(
        QStringLiteral("HSA-UQ - Hot-Spot Analysis with Uncertainty Quantification"));
    QApplication::setOrganizationName(QStringLiteral("HSA-UQ Project"));
    QApplication::setApplicationVersion(QString::fromLatin1(hsa::kApplicationVersion));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/resources/branding/app-icon.svg")));

    // Fusion keeps QSS and QPalette behaviour identical across Windows themes
    // and, importantly, gives combo popups and menus a predictable base.
    if (QStyle* fusion = QStyleFactory::create(QStringLiteral("Fusion"))) {
        QApplication::setStyle(fusion);
    }
    application.setFont(hsa::gui::baseFont(10.5, false));

    const QStringList arguments = QApplication::arguments();

    QString themeOverride;
    const int themeIndex = arguments.indexOf(QStringLiteral("--theme"));
    if (themeIndex >= 0 && themeIndex + 1 < arguments.size()) {
        themeOverride = arguments.at(themeIndex + 1).toLower();
    }

    const hsa::gui::ThemeMode initialTheme =
        themeOverride == QStringLiteral("light")
            ? hsa::gui::ThemeMode::Light
            : themeOverride == QStringLiteral("dark")
                  ? hsa::gui::ThemeMode::Dark
                  : hsa::gui::ThemeManager::persisted();

    hsa::gui::setLanguage(
        QSettings()
            .value(QStringLiteral("appearance/language"), QStringLiteral("en"))
            .toString());
    hsa::gui::ThemeManager::instance().apply(initialTheme);

    // Non-interactive QA mode: verify the runtime theme, popup and contrast
    // contract. Returns a non-zero exit code when an acceptance check fails.
    const int acceptanceIndex = arguments.indexOf(QStringLiteral("--ui-self-test"));
    if (acceptanceIndex >= 0) {
        const hsa::gui::UiAcceptanceResult result = hsa::gui::runUiAcceptance();
        QTextStream out(stdout);
        out << result.report;
        out.flush();
        if (acceptanceIndex + 1 < arguments.size() &&
            !arguments.at(acceptanceIndex + 1).startsWith(QStringLiteral("--"))) {
            const QString path = arguments.at(acceptanceIndex + 1);
            QDir().mkpath(QFileInfo(path).absolutePath());
            hsa::gui::writeUiAcceptanceReport(path);
        }
        return result.passed ? 0 : 1;
    }

    // Non-interactive QA mode: emit the WCAG contrast audit and exit.
    const int contrastIndex = arguments.indexOf(QStringLiteral("--contrast-report"));
    if (contrastIndex >= 0) {
        const QString report = hsa::gui::contrastReport();
        QTextStream out(stdout);
        out << report;
        out.flush();
        if (contrastIndex + 1 < arguments.size() &&
            !arguments.at(contrastIndex + 1).startsWith(QStringLiteral("--"))) {
            const QString path = arguments.at(contrastIndex + 1);
            QDir().mkpath(QFileInfo(path).absolutePath());
            hsa::gui::writeContrastReport(path);
        }
        return 0;
    }

    hsa::gui::MainWindow window;
    // Pages create their combo boxes after the initial theme was applied, so
    // tag their popup views now. This makes the very first dropdown a user
    // opens use the same item metrics as every later popup.
    hsa::gui::ThemeManager::instance().configurePopupWidgets();
    window.show();

    const int captureIndex = arguments.indexOf(QStringLiteral("--ui-capture"));
    const int dumpIndex = arguments.indexOf(QStringLiteral("--ui-dump"));
    const QString captureDirectory =
        captureIndex >= 0 && captureIndex + 1 < arguments.size()
            ? arguments.at(captureIndex + 1)
            : QString();
    const QString dumpPath = dumpIndex >= 0 && dumpIndex + 1 < arguments.size()
                                 ? arguments.at(dumpIndex + 1)
                                 : QString();

    if (!captureDirectory.isEmpty() || !dumpPath.isEmpty()) {
        QTimer::singleShot(900, &application, [&application, &window, captureDirectory,
                                               dumpPath] {
            if (!captureDirectory.isEmpty()) {
                window.captureUi(captureDirectory);
            }
            if (!dumpPath.isEmpty()) {
                QDir().mkpath(QFileInfo(dumpPath).absolutePath());
                window.dumpUi(dumpPath);
            }
            application.quit();
        });
    }

    return application.exec();
}
