#pragma once

#include "gui/theme/ThemeTokens.hpp"

#include <QObject>
#include <QPalette>
#include <QString>

class QAbstractItemView;

namespace hsa::gui {

// Single owner of the runtime visual state.
//
// ThemeManager applies a semantic Palette to the whole Qt application through
// all three QPalette colour groups, installs the token-built QSS and keeps
// popup item views (combo boxes, menus, completer lists) readable. Screens
// subscribe to themeChanged() instead of comparing colours themselves.
class ThemeManager final : public QObject {
    Q_OBJECT

public:
    static ThemeManager& instance();

    [[nodiscard]] ThemeMode current() const { return current_; }
    [[nodiscard]] const Palette& palette() const { return palette_; }
    [[nodiscard]] QString styleSheet(ThemeMode mode) const;
    [[nodiscard]] QPalette buildQtPalette(ThemeMode mode) const;

    void apply(ThemeMode mode, bool persist = true);
    void toggle();
    void configurePopupWidgets();

    static ThemeMode persisted();

signals:
    void themeChanged(ThemeMode mode);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    ThemeManager();
    void applyPopupPalette(QAbstractItemView* view);

    ThemeMode current_{ThemeMode::Light};
    Palette palette_;
    bool started_{false};
};

} // namespace hsa::gui
