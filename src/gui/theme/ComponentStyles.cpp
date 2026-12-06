#include "gui/theme/ThemeTokens.hpp"

#include <QColor>
#include <QList>
#include <QPair>
#include <QString>

#include <algorithm>

namespace hsa::gui {
namespace {

QString color(const QColor& value) {
    return value.name(QColor::HexRgb);
}

QString number(qreal value) {
    return QString::number(value, 'f', 1);
}

} // namespace

QString buildComponentStyleSheet(const Palette& p, const ThemeMetrics& m, ThemeMode mode) {
    const bool dark = mode == ThemeMode::Dark;
    const QString arrowDown =
        dark ? QStringLiteral(":/resources/icons/ui/chevron-down-dark.svg")
             : QStringLiteral(":/resources/icons/ui/chevron-down-light.svg");
    const QString arrowUp =
        dark ? QStringLiteral(":/resources/icons/ui/chevron-up-dark.svg")
             : QStringLiteral(":/resources/icons/ui/chevron-up-light.svg");
    const QString arrowDownDisabled =
        dark ? QStringLiteral(":/resources/icons/ui/chevron-down-disabled-dark.svg")
             : QStringLiteral(":/resources/icons/ui/chevron-down-disabled.svg");
    const QString arrowUpDisabled =
        dark ? QStringLiteral(":/resources/icons/ui/chevron-up-disabled-dark.svg")
             : QStringLiteral(":/resources/icons/ui/chevron-up-disabled.svg");
    const QString menuCheck =
        dark ? QStringLiteral(":/resources/icons/ui/menu-check-dark.svg")
             : QStringLiteral(":/resources/icons/ui/menu-check-light.svg");

    QString qss = QStringLiteral(R"QSS(
/* -----------------------------------------------------------------------
   Base surfaces
   ----------------------------------------------------------------------- */
QWidget {
    color: $text;
    font-family: "Segoe UI Variable Text", "Segoe UI", "Noto Sans", "Arial", sans-serif;
    font-size: $bodyPtpt;
    outline: 0;
}
QMainWindow, QDialog, QWidget#contentArea, QWidget#pageCanvas {
    background: $window;
}
QStackedWidget, QStackedWidget#pageStack, QWidget#pageViewport,
QScrollArea#pageScroll, QScrollArea#pageScroll > QWidget,
QScrollArea#pageScroll > QWidget > QWidget {
    background: transparent;
    border: none;
}
QScrollArea, QScrollArea > QWidget, QScrollArea > QWidget > QWidget {
    background: transparent;
    border: none;
}
QScrollArea > QWidget > QScrollBar {
    background: $surfaceTertiary;
}
QToolTip {
    background: $tooltipBg;
    color: $tooltipText;
    border: 1px solid $border;
    border-radius: 4px;
    padding: 6px 8px;
    font-size: $secondaryPtpt;
}

/* -----------------------------------------------------------------------
   Application chrome
   ----------------------------------------------------------------------- */
QMenuBar {
    background: $menuBar;
    color: $textSecondary;
    border: none;
    border-bottom: 1px solid $border;
    padding: 2px 8px;
    font-size: 10pt;
}
QMenuBar::item {
    background: transparent;
    color: $textSecondary;
    padding: 6px 10px;
    border-radius: 4px;
}
QMenuBar::item:selected, QMenuBar::item:pressed {
    background: $menuSelection;
    color: $text;
}
QFrame#topToolbar {
    background: $toolbar;
    border: none;
    border-bottom: 1px solid $toolbarBorder;
}
QLabel#toolbarBreadcrumb {
    color: $textSecondary;
    font-size: 10pt;
    font-weight: 600;
}
QPushButton#toolbarSearch {
    background: $surfaceSecondary;
    color: $textMuted;
    border: 1px solid $border;
    border-radius: 7px;
    padding: 6px 12px;
    text-align: left;
}
QPushButton#toolbarSearch:hover {
    background: $surfaceTertiary;
    border-color: $borderStrong;
    color: $textSecondary;
}
QPushButton#toolbarSearch:focus {
    border: 2px solid $focus;
    padding: 5px 11px;
}
QPushButton#toolbarIconButton, QPushButton#toolbarTheme {
    background: $toolbar;
    color: $textSecondary;
    border: 1px solid transparent;
    border-radius: 7px;
    padding: 6px 11px;
    font-weight: 500;
}
QPushButton#toolbarIconButton:hover, QPushButton#toolbarTheme:hover {
    background: $surfaceTertiary;
    color: $text;
    border-color: $border;
}
QPushButton#toolbarIconButton:pressed, QPushButton#toolbarTheme:pressed {
    background: $selection;
}
QPushButton#toolbarIconButton:focus, QPushButton#toolbarTheme:focus {
    border: 1px solid $focus;
}
QLabel#toolbarCaption {
    color: $textMuted;
    font-size: 9.5pt;
}

/* -----------------------------------------------------------------------
   Navigation
   ----------------------------------------------------------------------- */
QFrame#sidebar {
    background: $sidebar;
    border: none;
    border-right: 1px solid $sidebarBorder;
}
QLabel#sidebarBrand {
    color: $sidebarText;
    font-size: 19pt;
    font-weight: 700;
    letter-spacing: 0.5px;
}
QLabel#sidebarSubtitle {
    color: $sidebarMuted;
    font-size: 9pt;
    line-height: 1.25;
}
QLabel#sidebarVersion {
    color: $sidebarMuted;
    font-size: 8.5pt;
}
QLabel#navGroupLabel {
    color: $sidebarMuted;
    font-size: $navGroupPtpt;
    font-weight: 600;
    letter-spacing: 0.6px;
    padding: 14px 16px 4px 16px;
    background: transparent;
}
QPushButton#navButton {
    background: transparent;
    color: $sidebarText;
    border: none;
    border-left: 3px solid transparent;
    border-radius: 0;
    margin: 1px 8px;
    padding: 8px 12px;
    min-height: $navItemHeightpx;
    text-align: left;
    font-size: $navPtpt;
    font-weight: 500;
}
QPushButton#navButton:hover {
    background: $sidebarHover;
    color: $sidebarText;
    border-left: 3px solid transparent;
}
QPushButton#navButton[hovered="true"] {
    background: $sidebarHover;
    color: $sidebarText;
    border-left: 3px solid transparent;
}
QPushButton#navButton:checked {
    background: $sidebarActive;
    color: $sidebarActiveText;
    border-left: 3px solid $primary;
    font-weight: 600;
}
QPushButton#navButton:focus {
    border-left: 3px solid $focus;
}
QFrame#sidebar[collapsed="true"] QPushButton#navButton {
    padding-left: 0;
    padding-right: 0;
    text-align: center;
    border-left: none;
    min-height: $navItemHeightpx;
}
QFrame#sidebar[collapsed="true"] QPushButton#navButton[hovered="true"] {
    background: $sidebarHover;
}
QFrame#sidebar[collapsed="true"] QPushButton#navButton:checked {
    background: $sidebarActive;
    border-left: none;
    border-right: 3px solid $primary;
}
QFrame#sidebar[collapsed="true"] QLabel#navGroupLabel {
    padding: 10px 0 2px 0;
    text-align: center;
    font-size: 7.5pt;
}

/* -----------------------------------------------------------------------
   Typography and content containers
   ----------------------------------------------------------------------- */
QLabel#pageTitle {
    color: $text;
    font-size: $pageTitlePtpt;
    font-weight: 700;
}
QLabel#pageSubtitle {
    color: $textSecondary;
    font-size: $secondaryPtpt;
}
QLabel#sectionTitle {
    color: $text;
    font-size: $sectionTitlePtpt;
    font-weight: 650;
}
QLabel#sectionSubtitle {
    color: $textSecondary;
    font-size: $secondaryPtpt;
}
QLabel#eyebrow {
    color: $textMuted;
    font-size: 9pt;
    font-weight: 600;
    letter-spacing: 0.5px;
}
QLabel#fieldLabel {
    color: $textSecondary;
    font-size: 10pt;
    font-weight: 500;
}
QLabel#fieldHint {
    color: $textMuted;
    font-size: 9.5pt;
}
QLabel#wizardStep {
    background: $surfaceTertiary;
    color: $textSecondary;
    border: 1px solid $border;
    border-radius: 6px;
    padding: 6px 10px;
    font-size: 9.5pt;
}
QLabel#wizardStepActive {
    background: $primarySubtle;
    color: $actionText;
    border: 1px solid $actionText;
    border-radius: 6px;
    padding: 6px 10px;
    font-size: 9.5pt;
    font-weight: 650;
}
QFrame#pageHeader {
    background: transparent;
    border: none;
    border-bottom: 1px solid $border;
}
QFrame#panel {
    background: $surface;
    border: 1px solid $border;
    border-radius: $radiusMediumpx;
}
QFrame#metricCard {
    background: $surface;
    border: 1px solid $border;
    border-left: 3px solid $primary;
    border-radius: $radiusMediumpx;
}
QFrame#metricCard[emphasis="ok"] { border-left-color: $success; }
QFrame#metricCard[emphasis="warn"] { border-left-color: $warning; }
QFrame#metricCard[emphasis="critical"] { border-left-color: $error; }
QFrame#metricCard[emphasis="info"] { border-left-color: $info; }
QLabel#metricLabel {
    color: $textSecondary;
    font-size: $metricLabelPtpt;
    font-weight: 600;
}
QLabel#metricValue {
    color: $text;
    font-size: $metricValuePtpt;
    font-weight: 650;
}
QLabel#metricUnit {
    color: $textSecondary;
    font-size: $secondaryPtpt;
}
QFrame#heroCard {
    background: $surfaceElevated;
    border: 1px solid $borderStrong;
    border-left: 4px solid $primary;
    border-radius: $radiusMediumpx;
}
QFrame#heroCard[heroKind="ok"] { border-left-color: $success; }
QFrame#heroCard[heroKind="critical"] { border-left-color: $error; }
QFrame#heroCard[heroKind="range"] { border-left-color: $primary; }
QLabel#heroLabel {
    color: $textSecondary;
    font-size: $secondaryPtpt;
    font-weight: 600;
    text-transform: uppercase;
    letter-spacing: 0.5px;
}
QLabel#heroValue {
    color: $textPrimary;
    font-size: 26pt;
    font-weight: 700;
}
QLabel#heroUnit {
    color: $textSecondary;
    font-size: $secondaryPtpt;
}
QLabel#heroNote {
    color: $textSecondary;
    font-size: $secondaryPtpt;
    margin-top: 4px;
}
QLabel#stepTitle {
    color: $text;
    font-size: 10.5pt;
    font-weight: 600;
}
QLabel#note, QLabel#noteOk, QLabel#noteWarn {
    color: $text;
    font-size: $secondaryPtpt;
    border-left: 3px solid $info;
    background: $infoSubtle;
    border-radius: 4px;
    padding: 9px 12px;
}
QLabel#noteOk {
    border-left-color: $success;
    background: $successSubtle;
}
QLabel#noteWarn {
    border-left-color: $warning;
    background: $warningSubtle;
}
QFrame#separator {
    background: $border;
    border: none;
    max-height: 1px;
    min-height: 1px;
}

/* -----------------------------------------------------------------------
   Badges
   ----------------------------------------------------------------------- */
QLabel#badge {
    border-radius: 10px;
    padding: 3px 9px;
    font-size: $badgePtpt;
    font-weight: 650;
    background: $surfaceTertiary;
    color: $textSecondary;
    border: 1px solid $border;
}
QLabel#badge[badgeKind="synthetic"] { background: $syntheticSubtle; color: $syntheticText; border-color: $synthetic; }
QLabel#badge[badgeKind="analytical"] { background: $infoSubtle; color: $infoText; border-color: $info; }
QLabel#badge[badgeKind="fea"], QLabel#badge[badgeKind="pass"], QLabel#badge[badgeKind="verified"] {
    background: $successSubtle; color: $successText; border-color: $success;
}
QLabel#badge[badgeKind="benchmark"] { background: $infoSubtle; color: $infoText; border-color: $info; }
QLabel#badge[badgeKind="experimental"], QLabel#badge[badgeKind="fail"], QLabel#badge[badgeKind="not-validated"] {
    background: $errorSubtle; color: $errorText; border-color: $error;
}
QLabel#badge[badgeKind="info"] { background: $infoSubtle; color: $infoText; border-color: $info; }
QLabel#badge[badgeKind="warn"], QLabel#badge[badgeKind="pending"] {
    background: $warningSubtle; color: $warningText; border-color: $warning;
}

/* -----------------------------------------------------------------------
   Buttons
   ----------------------------------------------------------------------- */
QPushButton, QToolButton {
    background: $surface;
    color: $text;
    border: 1px solid $borderControl;
    border-radius: 6px;
    padding: 6px 14px;
    min-height: 20px;
    font-size: 10pt;
    font-weight: 500;
}
QPushButton:hover, QToolButton:hover {
    background: $surfaceSecondary;
    border-color: $actionText;
    color: $actionText;
}
QPushButton:pressed, QToolButton:pressed {
    background: $surfaceTertiary;
    color: $actionText;
}
QPushButton:focus, QToolButton:focus {
    border: 2px solid $focus;
    padding: 5px 13px;
}
QPushButton:disabled, QToolButton:disabled {
    background: $surfaceSecondary;
    color: $textDisabled;
    border-color: $border;
}
QPushButton[primary="true"], QPushButton[variant="primary"] {
    background: $primary;
    color: $onPrimary;
    border-color: $primary;
    font-weight: 600;
}
QPushButton[primary="true"]:hover, QPushButton[variant="primary"]:hover {
    background: $primaryHover;
    border-color: $primaryHover;
    color: $onPrimary;
}
QPushButton[primary="true"]:pressed, QPushButton[variant="primary"]:pressed {
    background: $primaryPressed;
    border-color: $primaryPressed;
    color: $onPrimary;
}
QPushButton[primary="true"]:disabled, QPushButton[variant="primary"]:disabled {
    background: $borderStrong;
    border-color: $borderStrong;
    color: $surface;
}
QPushButton[variant="ghost"], QToolButton[variant="ghost"] {
    background: transparent;
    border-color: transparent;
    color: $textSecondary;
}
QPushButton[variant="ghost"]:hover, QToolButton[variant="ghost"]:hover {
    background: $surfaceTertiary;
    border-color: $border;
    color: $text;
}
QPushButton[variant="tertiary"] {
    background: transparent;
    border-color: transparent;
    color: $actionText;
}
QPushButton[variant="tertiary"]:hover {
    background: $primarySubtle;
    color: $actionText;
}
QPushButton[danger="true"] {
    background: transparent;
    color: $errorText;
    border-color: $error;
}
QPushButton[danger="true"]:hover {
    background: $errorSubtle;
    color: $errorText;
    border-color: $error;
}
QPushButton[compact="true"] {
    padding: 4px 10px;
    min-height: 18px;
}

/* -----------------------------------------------------------------------
   Inputs
   ----------------------------------------------------------------------- */
QLineEdit, QPlainTextEdit, QTextEdit, QTextBrowser,
QComboBox, QSpinBox, QDoubleSpinBox, QDateEdit, QTimeEdit, QDateTimeEdit {
    background: $surface;
    color: $text;
    border: 1px solid $borderControl;
    border-radius: 6px;
    padding: 5px 9px;
    min-height: 20px;
    selection-background-color: $selection;
    selection-color: $selectionText;
    font-size: 10pt;
}
QLineEdit:focus, QPlainTextEdit:focus, QTextEdit:focus, QTextBrowser:focus,
QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus,
QDateEdit:focus, QTimeEdit:focus, QDateTimeEdit:focus {
    border: 2px solid $focus;
    padding: 4px 8px;
}
QLineEdit:disabled, QPlainTextEdit:disabled, QTextEdit:disabled, QTextBrowser:disabled,
QComboBox:disabled, QSpinBox:disabled, QDoubleSpinBox:disabled,
QDateEdit:disabled, QTimeEdit:disabled, QDateTimeEdit:disabled {
    background: $surfaceSecondary;
    color: $textDisabled;
    border-color: $border;
}
QLineEdit[readOnly="true"], QPlainTextEdit[readOnly="true"], QTextEdit[readOnly="true"] {
    background: $surfaceSunken;
}
QLineEdit:placeholder, QPlainTextEdit:placeholder {
    color: $textMuted;
}
QPlainTextEdit#executionLog, QPlainTextEdit#codeBlock {
    background: $surfaceSunken;
    border: 1px solid $border;
    border-radius: 6px;
    font-family: "Cascadia Mono", "Consolas", "Courier New", monospace;
    font-size: 9.5pt;
    padding: 8px;
}

QComboBox {
    combobox-popup: 0;
    padding-right: 30px;
}
QComboBox:focus {
    padding-right: 29px;
}
QComboBox::drop-down {
    subcontrol-origin: padding;
    subcontrol-position: top right;
    width: 28px;
    border: none;
    border-left: 1px solid $border;
    background: transparent;
    border-top-right-radius: 5px;
    border-bottom-right-radius: 5px;
}
QComboBox::drop-down:hover {
    background: $surfaceTertiary;
}
QComboBox::drop-down:disabled {
    border-left-color: $border;
    background: transparent;
}
QComboBox::down-arrow {
    image: url($arrowDown);
    width: 12px;
    height: 12px;
}
QComboBox::down-arrow:disabled {
    image: url($arrowDownDisabled);
}

/* The popup list is a separate item view: it must be styled explicitly. */
QComboBox QAbstractItemView,
QAbstractItemView#comboPopupView {
    background: $menu;
    color: $text;
    /* The popup container owns the outer frame so the item view can fill the
       available height without its own padding being clipped by Qt's popup
       size calculation on first open. */
    border: none;
    border-radius: 0;
    padding: 0;
    outline: 0;
    selection-background-color: $selection;
    selection-color: $selectionText;
    alternate-background-color: $surfaceSecondary;
}
QComboBoxPrivateContainer {
    background: $menu;
    border: 1px solid $borderControl;
    border-radius: 6px;
}
QComboBox QAbstractItemView::item,
QAbstractItemView#comboPopupView::item {
    /* Height comes from PopupItemDelegate so the popup size calculation and
       the painted rows agree on the first open as well as later opens. */
    min-height: 30px;
    padding: 4px 10px;
    border: none;
    border-radius: 4px;
    color: $text;
    background: transparent;
}
QComboBox QAbstractItemView::item:hover,
QAbstractItemView#comboPopupView::item:hover {
    background: $menuSelection;
    color: $text;
}
QComboBox QAbstractItemView::item:selected,
QAbstractItemView#comboPopupView::item:selected {
    background: $selection;
    color: $selectionText;
}
QComboBox QAbstractItemView::item:selected:hover,
QAbstractItemView#comboPopupView::item:selected:hover {
    background: $selection;
    color: $selectionText;
}
QComboBox QAbstractItemView::item:disabled,
QAbstractItemView#comboPopupView::item:disabled {
    color: $textDisabled;
    background: transparent;
}
QComboBox QAbstractItemView QScrollBar:vertical {
    background: transparent;
    width: 10px;
    margin: 2px;
}

QSpinBox, QDoubleSpinBox {
    padding-right: 28px;
}
QSpinBox:focus, QDoubleSpinBox:focus {
    padding-right: 27px;
}
QSpinBox::up-button, QDoubleSpinBox::up-button,
QDateEdit::up-button, QTimeEdit::up-button, QDateTimeEdit::up-button {
    subcontrol-origin: border;
    subcontrol-position: top right;
    width: 24px;
    border: none;
    border-left: 1px solid $border;
    background: transparent;
    border-top-right-radius: 5px;
}
QSpinBox::down-button, QDoubleSpinBox::down-button,
QDateEdit::down-button, QTimeEdit::down-button, QDateTimeEdit::down-button {
    subcontrol-origin: border;
    subcontrol-position: bottom right;
    width: 24px;
    border: none;
    border-left: 1px solid $border;
    background: transparent;
    border-bottom-right-radius: 5px;
}
QSpinBox::up-button:hover, QDoubleSpinBox::up-button:hover,
QSpinBox::down-button:hover, QDoubleSpinBox::down-button:hover {
    background: $surfaceTertiary;
}
QSpinBox::up-arrow, QDoubleSpinBox::up-arrow,
QDateEdit::up-arrow, QTimeEdit::up-arrow, QDateTimeEdit::up-arrow {
    image: url($arrowUp);
    width: 9px;
    height: 9px;
}
QSpinBox::down-arrow, QDoubleSpinBox::down-arrow,
QDateEdit::down-arrow, QTimeEdit::down-arrow, QDateTimeEdit::down-arrow {
    image: url($arrowDown);
    width: 9px;
    height: 9px;
}
QSpinBox::up-arrow:disabled, QDoubleSpinBox::up-arrow:disabled {
    image: url($arrowUpDisabled);
}
QSpinBox::down-arrow:disabled, QDoubleSpinBox::down-arrow:disabled {
    image: url($arrowDownDisabled);
}

QCheckBox, QRadioButton {
    color: $text;
    spacing: 8px;
    font-size: 10pt;
}
QCheckBox::indicator, QRadioButton::indicator {
    width: 17px;
    height: 17px;
    border: 1px solid $borderControl;
    background: $surface;
}
QCheckBox::indicator {
    border-radius: 4px;
}
QRadioButton::indicator {
    border-radius: 9px;
}
QCheckBox::indicator:hover, QRadioButton::indicator:hover {
    border-color: $primary;
}
QCheckBox::indicator:checked {
    background: $primary;
    border-color: $primary;
    image: url(:/resources/icons/ui/check.svg);
}
QRadioButton::indicator:checked {
    background: $primary;
    border-color: $primary;
    image: url(:/resources/icons/ui/radio-dot.svg);
}
QCheckBox::indicator:disabled, QRadioButton::indicator:disabled {
    background: $surfaceSecondary;
    border-color: $border;
}
QCheckBox::indicator:checked:disabled, QRadioButton::indicator:checked:disabled {
    background: $textDisabled;
    border-color: $textDisabled;
}

/* -----------------------------------------------------------------------
   Data views
   ----------------------------------------------------------------------- */
QTableWidget, QTableView, QTreeView, QListView {
    background: $surface;
    alternate-background-color: $surfaceSecondary;
    color: $text;
    border: 1px solid $border;
    border-radius: $radiusMediumpx;
    gridline-color: $divider;
    selection-background-color: $selection;
    selection-color: $selectionText;
    outline: 0;
}
QTableWidget::item, QTableView::item {
    padding: 6px 8px;
    border: none;
}
QTableWidget::item:selected, QTableView::item:selected,
QTreeView::item:selected, QListView::item:selected {
    background: $selection;
    color: $selectionText;
}
QTableWidget::item:alternate, QTableView::item:alternate {
    background: $surfaceSecondary;
}
QListView::item, QTreeView::item {
    min-height: 26px;
    padding: 4px 8px;
    border-radius: 4px;
}
QListView::item:hover, QTreeView::item:hover {
    background: $menuSelection;
}
QHeaderView {
    background: transparent;
    border: none;
}
QHeaderView::section {
    background: $surfaceTertiary;
    color: $textSecondary;
    border: none;
    border-right: 1px solid $border;
    border-bottom: 1px solid $border;
    padding: 8px 9px;
    font-weight: 600;
    font-size: 10pt;
}
QHeaderView::section:last {
    border-right: none;
}
QTableCornerButton::section {
    background: $surfaceTertiary;
    border: none;
    border-right: 1px solid $border;
    border-bottom: 1px solid $border;
}
QTableView QTableCornerButton::section {
    background: $surfaceTertiary;
}

/* -----------------------------------------------------------------------
   Tabs, grouping, progress and sliders
   ----------------------------------------------------------------------- */
QTabWidget::pane {
    border: 1px solid $border;
    border-radius: $radiusMediumpx;
    background: $surface;
    top: -1px;
}
QTabBar::tab {
    background: transparent;
    color: $textSecondary;
    border: none;
    border-bottom: 2px solid transparent;
    padding: 8px 14px;
    margin-right: 4px;
    font-size: 10pt;
    font-weight: 500;
}
QTabBar::tab:hover {
    color: $text;
    background: $surfaceTertiary;
    border-top-left-radius: 5px;
    border-top-right-radius: 5px;
}
QTabBar::tab:selected {
    color: $actionText;
    border-bottom-color: $actionText;
    font-weight: 600;
}
QTabBar::tab:disabled {
    color: $textDisabled;
}
QGroupBox {
    background: $surface;
    border: 1px solid $border;
    border-radius: $radiusMediumpx;
    margin-top: 14px;
    padding: 16px 14px 12px 14px;
    color: $text;
    font-weight: 600;
}
QGroupBox::title {
    subcontrol-origin: margin;
    left: 12px;
    padding: 0 5px;
    color: $textSecondary;
    background: $surface;
}
QProgressBar {
    background: $surfaceTertiary;
    border: 1px solid $border;
    border-radius: 5px;
    height: 10px;
    text-align: center;
    color: $textSecondary;
}
QProgressBar::chunk {
    background: $primary;
    border-radius: 4px;
}
QSlider::groove:horizontal {
    background: $surfaceTertiary;
    height: 5px;
    border-radius: 3px;
}
QSlider::sub-page:horizontal {
    background: $primary;
    height: 5px;
    border-radius: 3px;
}
QSlider::handle:horizontal {
    background: $surface;
    border: 2px solid $primary;
    width: 16px;
    height: 16px;
    margin: -6px 0;
    border-radius: 8px;
}
QSlider::handle:horizontal:hover {
    background: $primarySubtle;
}

/* -----------------------------------------------------------------------
   Splitters, docks and scrollbars
   ----------------------------------------------------------------------- */
QSplitter::handle {
    background: $border;
}
QSplitter::handle:horizontal { width: 1px; }
QSplitter::handle:vertical { height: 1px; }
QDockWidget {
    color: $text;
    titlebar-close-icon: none;
    titlebar-normal-icon: none;
}
QDockWidget::title {
    background: $surfaceTertiary;
    padding: 6px 9px;
    border-bottom: 1px solid $border;
}
QScrollBar:vertical {
    background: $surfaceTertiary;
    width: 11px;
    margin: 0;
    border: none;
    border-radius: 5px;
}
QScrollBar::handle:vertical {
    background: $borderStrong;
    min-height: 32px;
    border-radius: 5px;
    margin: 1px;
}
QScrollBar::handle:vertical:hover {
    background: $primary;
}
QScrollBar::handle:vertical:pressed {
    background: $primaryPressed;
}
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
    height: 0;
    background: none;
    border: none;
}
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
    background: transparent;
}
QScrollBar:horizontal {
    background: $surfaceTertiary;
    height: 11px;
    margin: 0;
    border: none;
    border-radius: 5px;
}
QScrollBar::handle:horizontal {
    background: $borderStrong;
    min-width: 32px;
    border-radius: 5px;
    margin: 1px;
}
QScrollBar::handle:horizontal:hover {
    background: $primary;
}
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
    width: 0;
    background: none;
    border: none;
}
QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal {
    background: transparent;
}

/* -----------------------------------------------------------------------
   Menus, calendars and message boxes
   ----------------------------------------------------------------------- */
QMenu {
    background: $menuBg;
    color: $text;
    border: 1px solid $borderControl;
    border-radius: 6px;
    padding: 6px;
}
QMenu::item {
    background: transparent;
    color: $text;
    padding: 7px 30px 7px 12px;
    border-radius: 4px;
    font-size: 10pt;
}
QMenu::item:selected {
    background: $menuSelection;
    color: $text;
}
QMenu::item:disabled {
    color: $textDisabled;
}
QMenu::separator {
    height: 1px;
    background: $border;
    margin: 5px 8px;
}
QMenu::indicator {
    width: 14px;
    height: 14px;
    margin-left: 6px;
}
QMenu::indicator:checked {
    image: url($menuCheck);
}
QCalendarWidget QWidget {
    background: $surface;
    color: $text;
    alternate-background-color: $surfaceSecondary;
}
QCalendarWidget QToolButton {
    background: transparent;
    color: $text;
    border: none;
    padding: 5px 8px;
}
QCalendarWidget QToolButton:hover {
    background: $surfaceTertiary;
}
QCalendarWidget QAbstractItemView {
    background: $surface;
    color: $text;
    selection-background-color: $selection;
    selection-color: $selectionText;
    outline: 0;
}
QCalendarWidget QWidget#qt_calendar_navigationbar {
    background: $surfaceTertiary;
    border-bottom: 1px solid $border;
}
QMessageBox {
    background: $window;
}
QMessageBox QLabel {
    color: $text;
}
QDialogButtonBox QPushButton {
    min-width: 80px;
}

/* -----------------------------------------------------------------------
   Toast notifications
   ----------------------------------------------------------------------- */
QLabel#toast {
    background: $surface;
    color: $text;
    border: 1px solid $borderStrong;
    border-radius: 6px;
    font-size: $secondaryPtpt;
    font-weight: 500;
}
QLabel#toast[toastKind="info"] {
    border-left: 3px solid $info;
}
QLabel#toast[toastKind="ok"] {
    border-left: 3px solid $success;
}
QLabel#toast[toastKind="warn"] {
    border-left: 3px solid $warning;
}
QLabel#toast[toastKind="error"] {
    border-left: 3px solid $error;
}

/* -----------------------------------------------------------------------
   Help tooltip
   ----------------------------------------------------------------------- */
QLabel#helpTooltip {
    background: $tooltipBg;
    color: $tooltipText;
    border: 1px solid $border;
    border-radius: 6px;
    font-size: $secondaryPtpt;
    padding: 8px 10px;
}

/* -----------------------------------------------------------------------
   Status bar
   ----------------------------------------------------------------------- */
QStatusBar {
    background: $statusBg;
    color: $statusText;
    border-top: 1px solid $border;
    font-size: 9.5pt;
}
QStatusBar::item {
    border: none;
}
QStatusBar QLabel {
    color: $statusText;
    font-size: 9.5pt;
}
QSplitter::handle:hover {
    background: $primary;
}
)QSS");

    // Substitution is deliberately table-driven and sorted longest-first.
    // This prevents "$text" from corrupting "$textSecondary", "$surface" from
    // corrupting "$surfaceSecondary", and so on.
    QList<QPair<QString, QString>> tokens{
        {QStringLiteral("$window"), color(p.windowBackground)},
        {QStringLiteral("$text"), color(p.textPrimary)},
        {QStringLiteral("$textSecondary"), color(p.textSecondary)},
        {QStringLiteral("$textMuted"), color(p.textMuted)},
        {QStringLiteral("$textDisabled"), color(p.textDisabled)},
        {QStringLiteral("$surfaceTertiary"), color(p.surfaceTertiary)},
        {QStringLiteral("$surfaceSecondary"), color(p.surfaceSecondary)},
        {QStringLiteral("$surfaceSunken"), color(p.surfaceSunken)},
        {QStringLiteral("$surface"), color(p.surface)},
        {QStringLiteral("$borderControl"), color(p.borderControl)},
        {QStringLiteral("$borderStrong"), color(p.borderStrong)},
        {QStringLiteral("$border"), color(p.border)},
        {QStringLiteral("$divider"), color(p.divider)},
        {QStringLiteral("$primaryPressed"), color(p.primaryPressed)},
        {QStringLiteral("$primaryHover"), color(p.primaryHover)},
        {QStringLiteral("$primarySubtle"), color(p.primarySubtle)},
        {QStringLiteral("$primary"), color(p.primary)},
        {QStringLiteral("$actionText"), color(p.actionText)},
        {QStringLiteral("$onPrimary"), color(p.onPrimary)},
        {QStringLiteral("$selectionText"), color(p.selectionText)},
        {QStringLiteral("$selection"), color(p.selection)},
        {QStringLiteral("$focus"), color(p.focusRing)},
        {QStringLiteral("$successSubtle"), color(p.successSubtle)},
        {QStringLiteral("$successText"), color(p.successText)},
        {QStringLiteral("$success"), color(p.success)},
        {QStringLiteral("$warningSubtle"), color(p.warningSubtle)},
        {QStringLiteral("$warningText"), color(p.warningText)},
        {QStringLiteral("$warning"), color(p.warning)},
        {QStringLiteral("$errorSubtle"), color(p.errorSubtle)},
        {QStringLiteral("$errorText"), color(p.errorText)},
        {QStringLiteral("$error"), color(p.error)},
        {QStringLiteral("$infoSubtle"), color(p.infoSubtle)},
        {QStringLiteral("$infoText"), color(p.infoText)},
        {QStringLiteral("$info"), color(p.info)},
        {QStringLiteral("$syntheticSubtle"), color(p.syntheticSubtle)},
        {QStringLiteral("$syntheticText"), color(p.syntheticText)},
        {QStringLiteral("$synthetic"), color(p.synthetic)},
        {QStringLiteral("$toolbarBorder"), color(p.toolbarBorder)},
        {QStringLiteral("$toolbar"), color(p.toolbarBackground)},
        {QStringLiteral("$sidebarBorder"), color(p.sidebarBorder)},
        {QStringLiteral("$sidebarMuted"), color(p.sidebarMuted)},
        {QStringLiteral("$sidebarText"), color(p.sidebarText)},
        {QStringLiteral("$sidebarHover"), color(p.sidebarHover)},
        {QStringLiteral("$sidebarActiveText"), color(p.sidebarActiveText)},
        {QStringLiteral("$sidebarActive"), color(p.sidebarActive)},
        {QStringLiteral("$sidebar"), color(p.sidebarBackground)},
        {QStringLiteral("$statusBg"), color(p.statusBackground)},
        {QStringLiteral("$statusText"), color(p.statusText)},
        {QStringLiteral("$menuBar"), color(p.menuBarBackground)},
        {QStringLiteral("$menuSelection"), color(p.menuSelection)},
        {QStringLiteral("$menuBg"), color(p.menuBackground)},
        {QStringLiteral("$menu"), color(p.menuBackground)},
        {QStringLiteral("$menuCheck"), menuCheck},
        {QStringLiteral("$tooltipBg"), color(p.tooltipBackground)},
        {QStringLiteral("$tooltipText"), color(p.tooltipText)},
        {QStringLiteral("$bodyPt"), number(m.bodyPt)},
        {QStringLiteral("$secondaryPt"), number(m.secondaryPt)},
        {QStringLiteral("$pageTitlePt"), number(m.pageTitlePt)},
        {QStringLiteral("$sectionTitlePt"), number(m.sectionTitlePt)},
        {QStringLiteral("$metricValuePt"), number(m.metricValuePt)},
        {QStringLiteral("$metricLabelPt"), number(m.metricLabelPt)},
        {QStringLiteral("$badgePt"), number(m.badgePt)},
        {QStringLiteral("$navPt"), number(m.navPt)},
        {QStringLiteral("$navGroupPt"), number(m.navGroupPt)},
        {QStringLiteral("$navItemHeight"), number(m.navItemHeight)},
        {QStringLiteral("$radiusMedium"), QString::number(m.radiusMedium)},
        {QStringLiteral("$arrowDownDisabled"), arrowDownDisabled},
        {QStringLiteral("$arrowDown"), arrowDown},
        {QStringLiteral("$arrowUpDisabled"), arrowUpDisabled},
        {QStringLiteral("$arrowUp"), arrowUp},
    };
    std::sort(tokens.begin(), tokens.end(),
              [](const auto& left, const auto& right) {
                  return left.first.size() > right.first.size();
              });
    for (const auto& token : tokens) {
        qss.replace(token.first, token.second);
    }

    return qss;
}

} // namespace hsa::gui
