#include "gui/main_window.hpp"
#include "gui/theme.hpp"
#include "hsa/version.hpp"

#include <QApplication>
#include <QIcon>

int main(int argc, char* argv[]) {
    QApplication application(argc, argv);
    QApplication::setApplicationName(QStringLiteral("HSA-UQ"));
    QApplication::setApplicationDisplayName(
        QStringLiteral("HSA-UQ - Hot-Spot Analysis with Uncertainty Quantification"));
    QApplication::setOrganizationName(QStringLiteral("HSA-UQ Project"));
    QApplication::setApplicationVersion(QString::fromLatin1(hsa::kApplicationVersion));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/resources/icons/hsa-uq.svg")));
    application.setFont(hsa::gui::baseFont(10, false));
    application.setStyleSheet(hsa::gui::styleSheet());

    hsa::gui::MainWindow window;
    window.show();
    return application.exec();
}
