#include "gui/theme/ThemeManager.hpp"

#include <QAbstractItemView>
#include <QApplication>
#include <QComboBox>
#include <QEvent>
#include <QSettings>
#include <QStyle>
#include <QWidget>

namespace hsa::gui {

ThemeMode ThemeManager::persisted() {
    QSettings settings;
    const QString value =
        settings.value(QStringLiteral("appearance/theme"), QStringLiteral("light")).toString();
    return value == QStringLiteral("dark") ? ThemeMode::Dark : ThemeMode::Light;
}

ThemeManager& ThemeManager::instance() {
    static ThemeManager manager;
    return manager;
}

ThemeManager::ThemeManager() {
    current_ = persisted();
    palette_ = current_ == ThemeMode::Dark ? makeDarkPalette() : makeLightPalette();
    if (qApp != nullptr) {
        qApp->installEventFilter(this);
        started_ = true;
    }
}

QPalette ThemeManager::buildQtPalette(ThemeMode mode) const {
    const Palette p = mode == ThemeMode::Dark ? makeDarkPalette() : makeLightPalette();
    QPalette result;

    auto fill = [&](QPalette::ColorGroup group, bool disabled) {
        const QColor text = disabled ? p.textDisabled : p.textPrimary;
        const QColor base = disabled ? p.surfaceSecondary : p.surface;
        const QColor button = disabled ? p.surfaceSecondary : p.surface;
        result.setColor(group, QPalette::Window, p.windowBackground);
        result.setColor(group, QPalette::WindowText, text);
        result.setColor(group, QPalette::Base, base);
        result.setColor(group, QPalette::AlternateBase, p.surfaceSecondary);
        result.setColor(group, QPalette::Text, text);
        result.setColor(group, QPalette::Button, button);
        result.setColor(group, QPalette::ButtonText, text);
        result.setColor(group, QPalette::BrightText, p.textInverse);
        result.setColor(group, QPalette::Highlight, p.selection);
        result.setColor(group, QPalette::HighlightedText, p.selectionText);
        result.setColor(group, QPalette::ToolTipBase, p.tooltipBackground);
        result.setColor(group, QPalette::ToolTipText, p.tooltipText);
        result.setColor(group, QPalette::PlaceholderText, disabled ? p.textDisabled : p.textMuted);
        result.setColor(group, QPalette::Link, disabled ? p.textDisabled : p.actionText);
        result.setColor(group, QPalette::LinkVisited,
                       disabled ? p.textDisabled : p.actionText);
        result.setColor(group, QPalette::Light, p.surface);
        result.setColor(group, QPalette::Midlight, p.surfaceSecondary);
        result.setColor(group, QPalette::Mid, p.border);
        result.setColor(group, QPalette::Dark, p.borderStrong);
        result.setColor(group, QPalette::Shadow, p.borderStrong);
    };

    fill(QPalette::Active, false);
    fill(QPalette::Inactive, false);
    fill(QPalette::Disabled, true);
    return result;
}

QString ThemeManager::styleSheet(ThemeMode mode) const {
    const Palette p = mode == ThemeMode::Dark ? makeDarkPalette() : makeLightPalette();
    return buildComponentStyleSheet(p, metrics(), mode);
}

void ThemeManager::apply(ThemeMode mode, bool persist) {
    current_ = mode;
    palette_ = mode == ThemeMode::Dark ? makeDarkPalette() : makeLightPalette();

    if (qApp != nullptr) {
        qApp->setPalette(buildQtPalette(mode));
        qApp->setStyleSheet(styleSheet(mode));
        if (!started_) {
            qApp->installEventFilter(this);
            started_ = true;
        }
        configurePopupWidgets();
    }

    if (persist) {
        QSettings settings;
        settings.setValue(QStringLiteral("appearance/theme"), themeSettingsValue(mode));
    }
    emit themeChanged(mode);
}

void ThemeManager::toggle() {
    apply(current_ == ThemeMode::Light ? ThemeMode::Dark : ThemeMode::Light);
}

void ThemeManager::applyPopupPalette(QAbstractItemView* view) {
    if (view == nullptr || qApp == nullptr) return;

    // A combo popup is a separate top-level window, so it does not inherit the
    // application palette the way an in-page list does. Give the view and its
    // popup container the menu-surface colours explicitly.
    QPalette popup = buildQtPalette(current_);
    auto fill = [&](QPalette::ColorGroup group, bool disabled) {
        popup.setColor(group, QPalette::Window, palette_.menuBackground);
        popup.setColor(group, QPalette::Base, palette_.menuBackground);
        popup.setColor(group, QPalette::Button, palette_.menuBackground);
        popup.setColor(group, QPalette::Text,
                       disabled ? palette_.textDisabled : palette_.textPrimary);
        popup.setColor(group, QPalette::WindowText,
                       disabled ? palette_.textDisabled : palette_.textPrimary);
        popup.setColor(group, QPalette::ButtonText,
                       disabled ? palette_.textDisabled : palette_.textPrimary);
        popup.setColor(group, QPalette::AlternateBase, palette_.surfaceSecondary);
        popup.setColor(group, QPalette::Highlight, palette_.selection);
        popup.setColor(group, QPalette::HighlightedText, palette_.selectionText);
        popup.setColor(group, QPalette::PlaceholderText,
                       disabled ? palette_.textDisabled : palette_.textMuted);
    };
    fill(QPalette::Active, false);
    fill(QPalette::Inactive, false);
    fill(QPalette::Disabled, true);

    view->setPalette(popup);
    view->setAutoFillBackground(true);
    view->setAlternatingRowColors(false);
    if (view->viewport() != nullptr) {
        view->viewport()->setPalette(popup);
        view->viewport()->setAutoFillBackground(true);
    }
    QWidget* container = view->window();
    if (container != nullptr && container != view &&
        container->windowType() == Qt::Popup) {
        container->setPalette(popup);
        container->setAutoFillBackground(true);
    }
}

void ThemeManager::configurePopupWidgets() {
    if (qApp == nullptr) return;
    const auto widgets = QApplication::allWidgets();
    for (QWidget* widget : widgets) {
        if (auto* combo = qobject_cast<QComboBox*>(widget)) {
            if (combo->view() != nullptr) {
                // Keep the object name stable so QSS can target the popup even
                // when Qt creates the private container lazily.
                if (combo->view()->objectName() != QStringLiteral("comboPopupView")) {
                    combo->view()->setObjectName(QStringLiteral("comboPopupView"));
                    combo->view()->style()->unpolish(combo->view());
                    combo->view()->style()->polish(combo->view());
                }
                combo->view()->ensurePolished();
                if (combo->view()->viewport() != nullptr) {
                    combo->view()->viewport()->ensurePolished();
                }
                applyPopupPalette(combo->view());
            }
        }
        if (auto* view = qobject_cast<QAbstractItemView*>(widget)) {
            if (view->windowType() == Qt::Popup) applyPopupPalette(view);
        }
    }
}

bool ThemeManager::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::Show || event->type() == QEvent::Polish) {
        if (auto* view = qobject_cast<QAbstractItemView*>(watched)) {
            if (view->windowType() == Qt::Popup) {
                // Qt reparents a combo popup into a separate top-level window,
                // so the "QComboBox QAbstractItemView" descendant selector no
                // longer matches. Tag it and re-polish so the popup item rules
                // (height, padding, hover states) apply on first open too.
                if (view->objectName() != QStringLiteral("comboPopupView")) {
                    view->setObjectName(QStringLiteral("comboPopupView"));
                    view->style()->unpolish(view);
                    view->style()->polish(view);
                    if (view->viewport() != nullptr) {
                        view->viewport()->style()->unpolish(view->viewport());
                        view->viewport()->style()->polish(view->viewport());
                    }
                }
                view->ensurePolished();
                if (view->viewport() != nullptr) view->viewport()->ensurePolished();
                applyPopupPalette(view);
            }
        }
    }
    return QObject::eventFilter(watched, event);
}

} // namespace hsa::gui
