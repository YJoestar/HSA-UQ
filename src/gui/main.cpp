#include "gui/main_window.hpp"
#include "gui/theme.hpp"
#include "hsa/version.hpp"

#include <QApplication>
#include <QIcon>
#include <QSettings>
#include <QTranslator>

int main(int argc, char* argv[]) {
    QApplication application(argc, argv);
    QApplication::setApplicationName(QStringLiteral("HSA-UQ"));
    QApplication::setApplicationDisplayName(
        QStringLiteral("HSA-UQ - Hot-Spot Analysis with Uncertainty Quantification"));
    QApplication::setOrganizationName(QStringLiteral("HSA-UQ Project"));
    QApplication::setApplicationVersion(QString::fromLatin1(hsa::kApplicationVersion));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/resources/branding/app-icon.svg")));
    application.setFont(hsa::gui::baseFont(10, false));
    QSettings settings;
    const bool dark = settings.value(QStringLiteral("appearance/theme"),
                                      QStringLiteral("light")).toString() ==
                      QStringLiteral("dark");
    hsa::gui::setTheme(dark ? hsa::gui::ThemeMode::Dark
                            : hsa::gui::ThemeMode::Light);
    hsa::gui::setLanguage(
        settings.value(QStringLiteral("appearance/language"), QStringLiteral("en"))
            .toString());
    application.setStyleSheet(hsa::gui::styleSheet(hsa::gui::currentTheme()));

    hsa::gui::MainWindow window;
    window.show();
    return application.exec();
}
