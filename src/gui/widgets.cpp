#include "gui/widgets.hpp"
#include "gui/theme.hpp"

#include <QAbstractItemView>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QSizePolicy>
#include <QStyle>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace hsa::gui {

QString formatNumber(double value, int digits) {
    if (!std::isfinite(value)) return QStringLiteral("n/a");
    if (value == 0.0) return QStringLiteral("0");
    const double magnitude = std::abs(value);
    if (magnitude >= 1.0e6 || magnitude < 1.0e-3) {
        return QString::number(value, 'e', digits);
    }
    QString text = QString::number(value, 'f', digits);
    while (text.contains('.') && text.endsWith('0')) text.chop(1);
    if (text.endsWith('.')) text.chop(1);
    if (text == QStringLiteral("-0")) text = QStringLiteral("0");
    return text;
}

QString formatScientific(double value, int digits) {
    if (!std::isfinite(value)) return QStringLiteral("n/a");
    return QString::number(value, 'e', digits);
}

QString formatPercent(double value, int digits) {
    if (!std::isfinite(value)) return QStringLiteral("n/a");
    return QString::number(value, 'f', digits) + QStringLiteral(" %");
}

QString originDisplayName(const QString& origin) {
    const QString value = origin.toLower();
    if (value == QStringLiteral("analytical")) return QStringLiteral("Analytical verification");
    if (value == QStringLiteral("synthetic")) return QStringLiteral("Synthetic demonstration");
    if (value == QStringLiteral("calculix_fea") || value == QStringLiteral("fea_calculix")) {
        return QStringLiteral("CalculiX-derived FEA");
    }
    if (value == QStringLiteral("independent_benchmark")) {
        return QStringLiteral("Independent benchmark");
    }
    if (value == QStringLiteral("experimental")) return QStringLiteral("Experimental data");
    return origin.isEmpty() ? QStringLiteral("Unspecified") : origin;
}

QString originBadgeKind(const QString& origin) {
    const QString value = origin.toLower();
    if (value == QStringLiteral("analytical")) return QStringLiteral("analytical");
    if (value == QStringLiteral("synthetic")) return QStringLiteral("synthetic");
    if (value == QStringLiteral("calculix_fea") || value == QStringLiteral("fea_calculix")) {
        return QStringLiteral("fea");
    }
    if (value == QStringLiteral("independent_benchmark")) {
        return QStringLiteral("benchmark");
    }
    if (value == QStringLiteral("experimental")) return QStringLiteral("experimental");
    return QStringLiteral("info");
}

BadgeLabel::BadgeLabel(const QString& text, const QString& kind, QWidget* parent)
    : QLabel(text, parent) {
    setObjectName(QStringLiteral("badge"));
    setAlignment(Qt::AlignCenter);
    setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
    setKind(kind);
}

void BadgeLabel::setKind(const QString& kind) {
    setProperty("badgeKind", kind);
    style()->unpolish(this);
    style()->polish(this);
}

MetricCard::MetricCard(QWidget* parent) : QFrame(parent) {
    setObjectName(QStringLiteral("metricCard"));
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 14, 16, 14);
    layout->setSpacing(3);

    auto* label = new QLabel(this);
    label->setObjectName(QStringLiteral("metricLabel"));
    layout->addWidget(label);

    auto* value = new QLabel(QStringLiteral("--"), this);
    value->setObjectName(QStringLiteral("metricValue"));
    value->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(value);

    auto* unit = new QLabel(this);
    unit->setObjectName(QStringLiteral("metricUnit"));
    layout->addWidget(unit);

    label->setProperty("role", "label");
    value->setProperty("role", "value");
    unit->setProperty("role", "unit");
}

void MetricCard::setData(const QString& label, const QString& value, const QString& unit,
                         const QString& emphasis) {
    const auto labels = findChildren<QLabel*>();
    for (auto* item : labels) {
        if (item->property("role") == QStringLiteral("label")) {
            item->setText(label);
        } else if (item->property("role") == QStringLiteral("value")) {
            item->setText(value);
        } else if (item->property("role") == QStringLiteral("unit")) {
            item->setText(unit);
        }
    }
    setProperty("emphasis", emphasis);
    style()->unpolish(this);
    style()->polish(this);
}

SectionPanel::SectionPanel(const QString& title, const QString& subtitle, QWidget* parent)
    : QFrame(parent) {
    setObjectName(QStringLiteral("panel"));
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(18, 16, 18, 18);
    outer->setSpacing(4);

    title_ = new QLabel(title, this);
    title_->setObjectName(QStringLiteral("sectionTitle"));
    title_->setWordWrap(true);
    outer->addWidget(title_);

    subtitle_ = new QLabel(subtitle, this);
    subtitle_->setObjectName(QStringLiteral("sectionSubtitle"));
    subtitle_->setWordWrap(true);
    subtitle_->setVisible(!subtitle.isEmpty());
    outer->addWidget(subtitle_);

    auto* content = new QWidget(this);
    body_ = new QVBoxLayout(content);
    body_->setContentsMargins(0, 10, 0, 0);
    body_->setSpacing(10);
    outer->addWidget(content);
}

void SectionPanel::setSubtitle(const QString& subtitle) {
    subtitle_->setText(subtitle);
    subtitle_->setVisible(!subtitle.isEmpty());
}

PageHeader::PageHeader(const QString& title, const QString& subtitle, QWidget* parent)
    : QFrame(parent) {
    setObjectName(QStringLiteral("pageHeader"));
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 18);
    layout->setSpacing(18);

    auto* textColumn = new QVBoxLayout;
    textColumn->setSpacing(3);
    title_ = new QLabel(title, this);
    title_->setObjectName(QStringLiteral("pageTitle"));
    title_->setWordWrap(true);
    textColumn->addWidget(title_);
    subtitle_ = new QLabel(subtitle, this);
    subtitle_->setObjectName(QStringLiteral("pageSubtitle"));
    subtitle_->setWordWrap(true);
    subtitle_->setVisible(!subtitle.isEmpty());
    textColumn->addWidget(subtitle_);
    layout->addLayout(textColumn, 1);

    actions_ = new QHBoxLayout;
    actions_->setSpacing(8);
    actions_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    layout->addLayout(actions_);
}

void PageHeader::setBadge(const QString& text, const QString& kind) {
    if (badge_ == nullptr) {
        badge_ = new QLabel(this);
        badge_->setObjectName(QStringLiteral("badge"));
        badge_->setAlignment(Qt::AlignCenter);
        actions_->insertWidget(0, badge_);
    }
    badge_->setText(text);
    badge_->setProperty("badgeKind", kind);
    badge_->style()->unpolish(badge_);
    badge_->style()->polish(badge_);
    badge_->setVisible(!text.isEmpty());
}

QLabel* makeNote(const QString& text, const QString& kind) {
    auto* label = new QLabel(text);
    label->setObjectName(kind);
    label->setWordWrap(true);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    return label;
}

void setupTable(QTableWidget* table, const QStringList& headers) {
    table->clear();
    table->setColumnCount(headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(32);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setHighlightSections(false);
    table->setWordWrap(false);
}

void appendTableRow(QTableWidget* table, const QStringList& values, const QString& tooltip) {
    const int row = table->rowCount();
    table->insertRow(row);
    for (int column = 0; column < values.size(); ++column) {
        auto* item = new QTableWidgetItem(values.at(column));
        item->setFlags(item->flags() & ~Qt::ItemIsEditable);
        if (column > 0) item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        if (!tooltip.isEmpty()) item->setToolTip(tooltip);
        table->setItem(row, column, item);
    }
}

void clearTable(QTableWidget* table) {
    table->setRowCount(0);
}

void fitTableRows(QTableWidget* table) {
    table->resizeRowsToContents();
    if (table->rowCount() > 0) {
        int total = table->horizontalHeader()->height();
        for (int row = 0; row < table->rowCount(); ++row) total += table->rowHeight(row);
        table->setMinimumHeight(std::min(total + 4, 420));
    }
}

void addFormRow(QFormLayout* form, const QString& label, QWidget* field,
                const QString& hint) {
    auto* wrapper = new QWidget;
    auto* layout = new QVBoxLayout(wrapper);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(2);
    layout->addWidget(field);
    if (!hint.isEmpty()) {
        auto* note = new QLabel(hint, wrapper);
        note->setObjectName(QStringLiteral("fieldHint"));
        note->setWordWrap(true);
        layout->addWidget(note);
    }
    form->addRow(label, wrapper);
}

} // namespace hsa::gui
