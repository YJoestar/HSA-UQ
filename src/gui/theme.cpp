#include "gui/theme.hpp"

#include "gui/theme/ThemeManager.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QSettings>
#include <QTranslator>

namespace hsa::gui {
namespace {

QTranslator* g_translator = nullptr;
QString g_language = QStringLiteral("en");

} // namespace

const Palette& palette() {
    return ThemeManager::instance().palette();
}

ThemeMode currentTheme() {
    return ThemeManager::instance().current();
}

void setTheme(ThemeMode mode) {
    ThemeManager::instance().apply(mode);
}

QString styleSheet() {
    return ThemeManager::instance().styleSheet(ThemeManager::instance().current());
}

QString styleSheet(ThemeMode mode) {
    return ThemeManager::instance().styleSheet(mode);
}

void setLanguage(const QString& languageCode) {
    g_language =
        languageCode == QStringLiteral("fr") ? QStringLiteral("fr") : QStringLiteral("en");
    if (g_translator != nullptr) {
        QCoreApplication::removeTranslator(g_translator);
        delete g_translator;
        g_translator = nullptr;
    }
    if (g_language == QStringLiteral("fr")) {
        g_translator = new QTranslator(qApp);
        const bool loaded =
            g_translator->load(QStringLiteral(":/resources/translations/hsa_fr.qm")) ||
            g_translator->load(QStringLiteral(":/translations/hsa_fr.qm")) ||
            g_translator->load(QStringLiteral(":/i18n/hsa_fr.qm")) ||
            g_translator->load(QDir(QCoreApplication::applicationDirPath())
                                   .filePath(QStringLiteral("../resources/translations/hsa_fr.qm"))) ||
            g_translator->load(
                QDir::current().filePath(QStringLiteral("resources/translations/hsa_fr.qm")));
        if (loaded) {
            QCoreApplication::installTranslator(g_translator);
        } else {
            delete g_translator;
            g_translator = nullptr;
        }
    }
    QSettings settings;
    settings.setValue(QStringLiteral("appearance/language"), g_language);
}

QString currentLanguage() {
    return g_language;
}

QFont baseFont(int pointSize, bool bold) {
    QFont font;
    font.setFamilies(QStringList{QStringLiteral("Segoe UI Variable Text"),
                                 QStringLiteral("Segoe UI"), QStringLiteral("Noto Sans"),
                                 QStringLiteral("Arial")});
    font.setPointSize(pointSize);
    font.setBold(bold);
    font.setStyleStrategy(QFont::PreferAntialias);
    return font;
}

} // namespace hsa::gui
