#pragma once

#include <QFrame>
#include <QLabel>
#include <QString>
#include <QStringList>
#include <QWidget>

class QFormLayout;
class QHBoxLayout;
class QLayout;
class QTableWidget;
class QVBoxLayout;

namespace hsa::gui {

[[nodiscard]] QString formatNumber(double value, int digits = 3);
[[nodiscard]] QString formatScientific(double value, int digits = 4);
[[nodiscard]] QString formatPercent(double value, int digits = 2);
[[nodiscard]] QString originDisplayName(const QString& origin);
[[nodiscard]] QString originBadgeKind(const QString& origin);

class BadgeLabel final : public QLabel {
public:
    explicit BadgeLabel(const QString& text, const QString& kind = QStringLiteral("info"),
                        QWidget* parent = nullptr);
    void setKind(const QString& kind);
};

class MetricCard final : public QFrame {
public:
    explicit MetricCard(QWidget* parent = nullptr);
    void setData(const QString& label, const QString& value, const QString& unit = {},
                 const QString& emphasis = {});
};

class SectionPanel final : public QFrame {
public:
    explicit SectionPanel(const QString& title, const QString& subtitle = {},
                          QWidget* parent = nullptr);
    [[nodiscard]] QVBoxLayout* body() const { return body_; }
    [[nodiscard]] QLabel* titleLabel() const { return title_; }
    void setSubtitle(const QString& subtitle);

private:
    QLabel* title_{nullptr};
    QLabel* subtitle_{nullptr};
    QVBoxLayout* body_{nullptr};
};

class PageHeader final : public QFrame {
public:
    explicit PageHeader(const QString& title, const QString& subtitle = {},
                        QWidget* parent = nullptr);
    [[nodiscard]] QHBoxLayout* actions() const { return actions_; }
    void setBadge(const QString& text, const QString& kind);

private:
    QLabel* title_{nullptr};
    QLabel* subtitle_{nullptr};
    QHBoxLayout* actions_{nullptr};
    QLabel* badge_{nullptr};
};

[[nodiscard]] QLabel* makeNote(const QString& text,
                               const QString& kind = QStringLiteral("note"));

[[nodiscard]] QWidget* makeToastHost(QWidget* parent = nullptr);

void showToast(QWidget* host, const QString& message, const QString& kind = QStringLiteral("info"),
               int durationMs = 4000);

[[nodiscard]] QLabel* makeHelpTooltip(const QString& title, const QString& body,
                                      QWidget* parent = nullptr);

void setupTable(QTableWidget* table, const QStringList& headers);
void appendTableRow(QTableWidget* table, const QStringList& values,
                    const QString& tooltip = {});
void clearTable(QTableWidget* table);
void fitTableRows(QTableWidget* table);

void addFormRow(QFormLayout* form, const QString& label, QWidget* field,
                const QString& hint = {});

} // namespace hsa::gui
