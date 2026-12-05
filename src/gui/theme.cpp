#include "gui/theme.hpp"

#include <QApplication>
#include <QPalette>
#include <QSettings>
#include <QCoreApplication>
#include <QTranslator>
#include <QDir>
#include <QFile>
#include <QTextStream>

namespace hsa::gui {

namespace {
Palette makeLightPalette() {
    return Palette{};
}

Palette makeDarkPalette() {
    return Palette{
        QColor(0xe8, 0xf0, 0xf7),
        QColor(0xa8, 0xba, 0xca),
        QColor(0x39, 0x4d, 0x60),
        QColor(0x16, 0x24, 0x31),
        QColor(0x0d, 0x17, 0x24),
        QColor(0x66, 0xa8, 0xd8),
        QColor(0x0f, 0x29, 0x43),
        QColor(0x30, 0xb7, 0xaa),
        QColor(0xf0, 0xb4, 0x45),
        QColor(0xf0, 0x77, 0x77),
        QColor(0x7b, 0xd4, 0x99),
        QColor(0x22, 0x38, 0x4b),
    };
}

ThemeMode g_theme = ThemeMode::Light;
Palette g_palette = makeLightPalette();
QTranslator* g_translator = nullptr;
QString g_language = QStringLiteral("en");
}

const Palette& palette() {
    return g_palette;
}

ThemeMode currentTheme() { return g_theme; }

void setTheme(ThemeMode mode) {
    g_theme = mode;
    g_palette = mode == ThemeMode::Dark ? makeDarkPalette() : makeLightPalette();
    QSettings settings;
    settings.setValue(QStringLiteral("appearance/theme"),
                      mode == ThemeMode::Dark ? QStringLiteral("dark") : QStringLiteral("light"));
}

void setLanguage(const QString& languageCode) {
    g_language = languageCode == QStringLiteral("fr") ? QStringLiteral("fr")
                                                       : QStringLiteral("en");
    if (g_translator != nullptr) {
        QCoreApplication::removeTranslator(g_translator);
        delete g_translator;
        g_translator = nullptr;
    }
    if (g_language == QStringLiteral("fr")) {
        g_translator = new QTranslator(qApp);
        bool loaded = false;
        if (g_translator->load(QStringLiteral(":/resources/translations/hsa_fr.qm")) ||
            g_translator->load(QStringLiteral(":/translations/hsa_fr.qm")) ||
            g_translator->load(QStringLiteral(":/i18n/hsa_fr.qm")) ||
            g_translator->load(QDir(QCoreApplication::applicationDirPath())
                                   .filePath(QStringLiteral("../resources/translations/hsa_fr.qm"))) ||
            g_translator->load(QDir::current().filePath(
                                   QStringLiteral("resources/translations/hsa_fr.qm")))) {
            loaded = true;
            QCoreApplication::installTranslator(g_translator);
        }
        QFile trace(QStringLiteral("D:/HCU CQ/lang-debug.txt"));
        if (trace.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QTextStream out(&trace);
            out << "requested=" << g_language << "\nloaded=" << (loaded ? "yes" : "no")
                << "\ntranslation="
                << QCoreApplication::translate("MainWindow", "Overview") << "\n";
        }
    }
    QSettings settings;
    settings.setValue(QStringLiteral("appearance/language"), g_language);
}

QString currentLanguage() { return g_language; }

QFont baseFont(int pointSize, bool bold) {
    QFont font(QStringLiteral("Segoe UI"));
    font.setPointSize(pointSize);
    font.setBold(bold);
    font.setStyleStrategy(QFont::PreferAntialias);
    return font;
}

QString styleSheet() {
    const auto& p = palette();
    return QStringLiteral(R"QSS(
QWidget {
    color: #1c2a3a;
    font-family: "Segoe UI", "Arial", sans-serif;
    font-size: 10pt;
}
QMainWindow, #contentArea {
    background: #f4f7fa;
}
#topToolbar {
    background: #ffffff;
    border-bottom: 1px solid #d8e0e8;
}
#toolbarBreadcrumb {
    color: #5b6b7c;
    font-size: 9pt;
    font-weight: 600;
}
#toolbarSearch {
    color: #66788a;
    background: #f4f7fa;
    border: 1px solid #d8e0e8;
    text-align: left;
    padding-left: 12px;
}
#sidebar {
    background: #17324d;
}
#sidebarBrand {
    color: #ffffff;
    font-size: 19pt;
    font-weight: 700;
    letter-spacing: 1px;
}
#sidebarSubtitle {
    color: #b9c9da;
    font-size: 8pt;
}
#sidebarVersion {
    color: #93a8bd;
    font-size: 8pt;
}
QPushButton#navButton {
    color: #d8e4f0;
    background: transparent;
    border: none;
    border-left: 3px solid transparent;
    text-align: left;
    padding: 9px 14px;
    font-size: 10pt;
}
QPushButton#navButton:hover {
    background: rgba(255,255,255,0.06);
    color: #ffffff;
}
QPushButton#navButton:checked {
    background: rgba(255,255,255,0.10);
    border-left: 3px solid #4fa3c7;
    color: #ffffff;
    font-weight: 600;
}
QLabel#pageTitle {
    font-size: 21pt;
    font-weight: 650;
    color: #10263d;
}
QLabel#pageSubtitle {
    color: #5b6b7c;
    font-size: 9.5pt;
}
QFrame#pageHeader {
    border-bottom: 1px solid #d8e0e8;
    background: transparent;
}
QLabel#sectionTitle {
    font-size: 12pt;
    font-weight: 650;
    color: #17324d;
}
QFrame#panel {
    background: #ffffff;
    border: 1px solid #d8e0e8;
    border-radius: 2px;
}
QFrame#metricCard {
    background: #ffffff;
    border: 1px solid #d8e0e8;
    border-left: 3px solid #1f4e79;
    border-radius: 2px;
}
QFrame#metricCard[emphasis="ok"] { border-left-color: #0f766e; }
QFrame#metricCard[emphasis="warn"] { border-left-color: #b45309; }
QFrame#metricCard[emphasis="critical"] { border-left-color: #b91c1c; }
QLabel#metricLabel {
    color: #5b6b7c;
    font-size: 8pt;
    text-transform: uppercase;
    letter-spacing: 1px;
}
QLabel#metricValue {
    font-size: 17pt;
    font-weight: 650;
    color: #10263d;
}
QLabel#metricUnit {
    color: #5b6b7c;
    font-size: 9pt;
}
QLabel#badge {
    border-radius: 3px;
    padding: 2px 8px;
    font-size: 8pt;
    font-weight: 700;
    letter-spacing: 0.6px;
}
QLabel#badge[badgeKind="synthetic"] { background: #fef3c7; color: #854d0e; }
QLabel#badge[badgeKind="analytical"] { background: #dbeafe; color: #1e40af; }
QLabel#badge[badgeKind="fea"] { background: #dcfce7; color: #166534; }
QLabel#badge[badgeKind="benchmark"] { background: #ede9fe; color: #5b21b6; }
QLabel#badge[badgeKind="experimental"] { background: #fee2e2; color: #991b1b; }
QLabel#badge[badgeKind="pass"] { background: #dcfce7; color: #166534; }
QLabel#badge[badgeKind="fail"] { background: #fee2e2; color: #991b1b; }
QLabel#badge[badgeKind="info"] { background: #e2e8f0; color: #334155; }
QLabel#badge[badgeKind="warn"] { background: #ffedd5; color: #9a3412; }
QLabel#note {
    background: #f1f5f9;
    border-left: 3px solid #1f4e79;
    padding: 9px 12px;
    color: #334155;
}
QLabel#noteWarn {
    background: #fff7ed;
    border-left: 3px solid #b45309;
    padding: 9px 12px;
    color: #7c3e0a;
}
QLabel#noteOk {
    background: #f0fdfa;
    border-left: 3px solid #0f766e;
    padding: 9px 12px;
    color: #115e59;
}
QPushButton {
    background: #ffffff;
    border: 1px solid #cbd5e1;
    border-radius: 3px;
    padding: 7px 14px;
    color: #1f3a56;
}
QPushButton:hover { background: #f1f5f9; border-color: #94a3b8; }
QPushButton:pressed { background: #e2e8f0; }
QPushButton:disabled { color: #94a3b8; background: #f8fafc; }
QPushButton[primary="true"] {
    background: #1f4e79;
    border: 1px solid #1f4e79;
    color: #ffffff;
    font-weight: 600;
}
QPushButton[primary="true"]:hover { background: #25608f; }
QPushButton[primary="true"]:disabled { background: #93a8bd; border-color: #93a8bd; }
QPushButton[danger="true"] { color: #b91c1c; border-color: #f0b4b4; }
QLineEdit, QComboBox, QDoubleSpinBox, QSpinBox, QPlainTextEdit, QTextBrowser {
    background: #ffffff;
    border: 1px solid #cbd5e1;
    border-radius: 2px;
    padding: 5px 7px;
    selection-background-color: #cfe3f3;
}
QLineEdit:focus, QComboBox:focus, QDoubleSpinBox:focus, QSpinBox:focus,
QPlainTextEdit:focus {
    border: 1px solid #1f4e79;
}
QComboBox::drop-down { border: none; width: 22px; }
QComboBox QAbstractItemView {
    background: #ffffff;
    border: 1px solid #cbd5e1;
    selection-background-color: #dbeafe;
    selection-color: #1c2a3a;
}
QTableWidget {
    background: #ffffff;
    border: 1px solid #d8e0e8;
    gridline-color: #e6ecf2;
    alternate-background-color: #f8fafc;
}
QTableWidget::item { padding: 4px 6px; }
QHeaderView::section {
    background: #edf2f7;
    color: #1f3a56;
    border: none;
    border-right: 1px solid #d8e0e8;
    border-bottom: 1px solid #d8e0e8;
    padding: 6px 8px;
    font-weight: 600;
}
QTabWidget::pane {
    border: 1px solid #d8e0e8;
    background: #ffffff;
    top: -1px;
}
QTabBar::tab {
    background: #e9eef4;
    color: #44576b;
    border: 1px solid #d8e0e8;
    border-bottom: none;
    padding: 7px 16px;
    margin-right: 2px;
}
QTabBar::tab:selected {
    background: #ffffff;
    color: #17324d;
    font-weight: 600;
}
QLabel#wizardStep {
    background: #edf2f7;
    border: 1px solid #d8e0e8;
    border-radius: 3px;
    color: #5b6b7c;
    padding: 4px 8px;
}
QLabel#wizardStepActive {
    background: #dbeafe;
    border: 1px solid #1f4e79;
    border-radius: 3px;
    color: #17324d;
    font-weight: 700;
    padding: 4px 8px;
}
QGroupBox {
    border: 1px solid #d8e0e8;
    border-radius: 2px;
    margin-top: 12px;
    padding: 14px 12px 10px 12px;
    background: #ffffff;
    font-weight: 600;
    color: #17324d;
}
QGroupBox::title {
    subcontrol-origin: margin;
    left: 10px;
    padding: 0 4px;
}
QScrollArea { border: none; background: transparent; }
QScrollBar:vertical { background: #eef2f6; width: 11px; margin: 0; }
QScrollBar::handle:vertical { background: #b8c6d6; min-height: 28px; border-radius: 4px; }
QScrollBar::handle:vertical:hover { background: #94a8bd; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar:horizontal { background: #eef2f6; height: 11px; }
QScrollBar::handle:horizontal { background: #b8c6d6; min-width: 28px; border-radius: 4px; }
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
QStatusBar { background: #17324d; color: #d8e4f0; }
QSplitter::handle { background: #d8e0e8; }
)QSS");
}

QString styleSheet(ThemeMode mode) {
    if (mode == ThemeMode::Light) return styleSheet();
    return QStringLiteral(R"QSS(
QWidget {
    color: #e8f0f7;
    font-family: "Segoe UI", "Arial", sans-serif;
    font-size: 10pt;
}
QMainWindow, #contentArea, QScrollArea, QScrollArea > QWidget {
    background: #0d1724;
}
#topToolbar { background: #111f2e; border-bottom: 1px solid #394d60; }
#toolbarBreadcrumb { color: #a8baca; font-size: 9pt; font-weight: 600; }
#toolbarSearch { color: #a8baca; background: #162431; border: 1px solid #456077;
    text-align: left; padding-left: 12px; }
#sidebar { background: #0f293f; border-right: 1px solid #394d60; }
#sidebarBrand { color: #ffffff; font-size: 19pt; font-weight: 700; letter-spacing: 1px; }
#sidebarSubtitle, #sidebarVersion { color: #a8bacA; font-size: 8pt; }
QPushButton#navButton { color: #d9e7f2; background: transparent; border: none;
    border-left: 3px solid transparent; text-align: left; padding: 9px 14px; }
QPushButton#navButton:hover { background: rgba(255,255,255,0.055); color: #ffffff; }
QPushButton#navButton:checked { background: rgba(102,168,216,0.16);
    border-left: 3px solid #66a8d8; color: #ffffff; font-weight: 600; }
QLabel#pageTitle { font-size: 21pt; font-weight: 650; color: #f2f7fb; }
QLabel#pageSubtitle, QLabel#metricUnit { color: #a8bacA; font-size: 9.5pt; }
QFrame#pageHeader { border-bottom: 1px solid #394d60; background: transparent; }
QLabel#sectionTitle { font-size: 12pt; font-weight: 650; color: #dceaf4; }
QFrame#panel, QFrame#metricCard {
    background: #162431; border: 1px solid #394d60; border-radius: 4px;
}
QFrame#metricCard { border-left: 3px solid #66a8d8; }
QFrame#metricCard[emphasis="ok"] { border-left-color: #30b7aa; }
QFrame#metricCard[emphasis="warn"] { border-left-color: #f0b445; }
QFrame#metricCard[emphasis="critical"] { border-left-color: #f07777; }
QLabel#metricLabel { color: #a8bacA; font-size: 8pt; letter-spacing: 1px; }
QLabel#metricValue { font-size: 17pt; font-weight: 650; color: #f2f7fb; }
QLabel#badge { border-radius: 3px; padding: 2px 8px; font-size: 8pt; font-weight: 700; }
QLabel#badge[badgeKind="synthetic"] { background: #51401f; color: #ffd98a; }
QLabel#badge[badgeKind="analytical"] { background: #173953; color: #a8d7ff; }
QLabel#badge[badgeKind="fea"] { background: #16443e; color: #88ded4; }
QLabel#badge[badgeKind="benchmark"] { background: #342a55; color: #cfc1ff; }
QLabel#badge[badgeKind="experimental"] { background: #502a2a; color: #ffc2c2; }
QLabel#badge[badgeKind="pass"] { background: #16443e; color: #88ded4; }
QLabel#badge[badgeKind="fail"] { background: #502a2a; color: #ffc2c2; }
QLabel#badge[badgeKind="info"], QLabel#badge[badgeKind="warn"] { background: #2b3f51; color: #dceaf4; }
QLabel#note { background: #172938; border-left: 3px solid #66a8d8; padding: 9px 12px; color: #c8d6e2; }
QLabel#noteWarn { background: #3b3020; border-left: 3px solid #f0b445; padding: 9px 12px; color: #ffdda1; }
QLabel#noteOk { background: #173832; border-left: 3px solid #30b7aa; padding: 9px 12px; color: #b1ebe5; }
QPushButton { background: #1a2a38; border: 1px solid #456077; border-radius: 3px;
    padding: 7px 14px; color: #dceaf4; }
QPushButton:hover { background: #22394a; border-color: #66a8d8; }
QPushButton:pressed { background: #2b4659; }
QPushButton:disabled { color: #71879a; background: #121f2b; }
QPushButton[primary="true"] { background: #287ca4; border: 1px solid #287ca4; color: #ffffff; font-weight: 600; }
QPushButton[primary="true"]:hover { background: #348fb8; }
QPushButton[danger="true"] { color: #ffc2c2; border-color: #7a4141; }
QLineEdit, QComboBox, QDoubleSpinBox, QSpinBox, QPlainTextEdit, QTextBrowser {
    background: #111e29; border: 1px solid #456077; border-radius: 2px; padding: 5px 7px;
    selection-background-color: #287ca4;
}
QLineEdit:focus, QComboBox:focus, QDoubleSpinBox:focus, QSpinBox:focus, QPlainTextEdit:focus {
    border: 1px solid #66a8d8;
}
QComboBox::drop-down { border: none; width: 22px; }
QComboBox QAbstractItemView { background: #111e29; border: 1px solid #456077;
    selection-background-color: #287ca4; selection-color: #ffffff; }
QTableWidget { background: #162431; border: 1px solid #394d60; gridline-color: #2f4354;
    alternate-background-color: #1a2b39; }
QTableWidget::item { padding: 4px 6px; }
QHeaderView::section { background: #1d3344; color: #dceaf4; border: none;
    border-right: 1px solid #394d60; border-bottom: 1px solid #394d60; padding: 6px 8px; font-weight: 600; }
QTabWidget::pane { border: 1px solid #394d60; background: #162431; top: -1px; }
QTabBar::tab { background: #1a2a38; color: #a8bacA; border: 1px solid #394d60;
    border-bottom: none; padding: 7px 16px; margin-right: 2px; }
QTabBar::tab:selected { background: #162431; color: #f2f7fb; font-weight: 600; }
QLabel#wizardStep { background: #1a2a38; border: 1px solid #394d60;
    border-radius: 3px; color: #a8baca; padding: 4px 8px; }
QLabel#wizardStepActive { background: #173953; border: 1px solid #66a8d8;
    border-radius: 3px; color: #dceaf4; font-weight: 700; padding: 4px 8px; }
QGroupBox { border: 1px solid #394d60; border-radius: 4px; margin-top: 12px;
    padding: 14px 12px 10px 12px; background: #162431; font-weight: 600; color: #dceaf4; }
QScrollArea { border: none; background: transparent; }
QScrollBar:vertical { background: #0d1724; width: 11px; margin: 0; }
QScrollBar::handle:vertical { background: #456077; min-height: 28px; border-radius: 4px; }
QScrollBar::handle:vertical:hover { background: #66a8d8; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QStatusBar { background: #0f293f; color: #d9e7f2; }
QSplitter::handle { background: #394d60; }
)QSS");
}

} // namespace hsa::gui
