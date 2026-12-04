#include "gui/theme.hpp"

#include <QApplication>

namespace hsa::gui {

const Palette& palette() {
    static const Palette instance;
    return instance;
}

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

} // namespace hsa::gui
