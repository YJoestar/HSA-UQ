#include "gui/plot_widget.hpp"
#include "gui/theme.hpp"
#include "gui/widgets.hpp"

#include <QFontMetrics>
#include <QPaintEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QRectF>

#include <algorithm>
#include <cmath>
#include <limits>

namespace hsa::gui {
namespace {

constexpr double kEpsilon = 1.0e-12;

QVector<double> niceTicks(double minValue, double maxValue, int targetCount) {
    QVector<double> ticks;
    if (!std::isfinite(minValue) || !std::isfinite(maxValue) || maxValue <= minValue) {
        return ticks;
    }
    const double span = maxValue - minValue;
    const double rough = span / std::max(2, targetCount - 1);
    const double exponent = std::floor(std::log10(rough));
    const double base = std::pow(10.0, exponent);
    double step = base;
    for (double multiplier : {1.0, 2.0, 2.5, 5.0, 10.0}) {
        step = multiplier * base;
        if (step >= rough) break;
    }
    const double first = std::ceil(minValue / step) * step;
    for (double value = first; value <= maxValue + step * 1e-6; value += step) {
        ticks.push_back(value);
    }
    if (ticks.isEmpty()) ticks.push_back(minValue);
    return ticks;
}

QVector<int> decadeTicks(double minLog, double maxLog) {
    QVector<int> values;
    int first = static_cast<int>(std::floor(minLog));
    int last = static_cast<int>(std::ceil(maxLog));
    if (last < first) std::swap(first, last);
    const int span = last - first;
    int step = 1;
    if (span > 9) step = static_cast<int>(std::ceil(span / 9.0));
    for (int exponent = first; exponent <= last; exponent += step) values.push_back(exponent);
    return values;
}

QString decadeLabel(int exponent) {
    return QStringLiteral("1e%1").arg(exponent);
}

QString axisTickLabel(double value) {
    return formatNumber(value, std::abs(value) >= 100.0 ? 0 : 2);
}

} // namespace

PlotWidget::PlotWidget(QWidget* parent) : QWidget(parent) {
    setMinimumSize(320, 220);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    setBackgroundRole(QPalette::Base);
    setAutoFillBackground(false);
}

void PlotWidget::setTitle(const QString& title) {
    title_ = title;
    update();
}

void PlotWidget::setAxisTitles(const QString& x, const QString& y) {
    xLabel_ = x;
    yLabel_ = y;
    update();
}

void PlotWidget::setSeries(const QVector<PlotSeries>& series, bool logX, bool logY) {
    series_ = series;
    bars_.clear();
    logX_ = logX;
    logY_ = logY;
    mode_ = series_.isEmpty() ? Mode::Empty : Mode::Lines;
    update();
}

void PlotWidget::setBars(const QVector<PlotBar>& bars, bool logY) {
    bars_ = bars;
    series_.clear();
    logX_ = false;
    logY_ = logY;
    mode_ = bars_.isEmpty() ? Mode::Empty : Mode::Bars;
    update();
}

void PlotWidget::setEmptyMessage(const QString& message) {
    emptyMessage_ = message;
    update();
}

void PlotWidget::clear() {
    series_.clear();
    bars_.clear();
    mode_ = Mode::Empty;
    update();
}

QSize PlotWidget::sizeHint() const {
    return QSize(620, 310);
}

QSize PlotWidget::minimumSizeHint() const {
    return QSize(320, 220);
}

QRectF PlotWidget::plotArea() const {
    const qreal left = 70.0;
    const qreal right = 20.0;
    const qreal top = title_.isEmpty() ? 20.0 : 38.0;
    const qreal bottom = 54.0;
    QRectF area(left, top, std::max<qreal>(40.0, width() - left - right),
                std::max<qreal>(40.0, height() - top - bottom));
    return area;
}

void PlotWidget::computeBounds(double& xMin, double& xMax, double& yMin,
                               double& yMax) const {
    xMin = std::numeric_limits<double>::max();
    xMax = std::numeric_limits<double>::lowest();
    yMin = std::numeric_limits<double>::max();
    yMax = std::numeric_limits<double>::lowest();

    auto includeX = [&](double value) {
        if (!std::isfinite(value)) return;
        if (logX_ && value <= 0.0) return;
        const double transformed = logX_ ? std::log10(value) : value;
        xMin = std::min(xMin, transformed);
        xMax = std::max(xMax, transformed);
    };
    auto includeY = [&](double value) {
        if (!std::isfinite(value)) return;
        if (logY_ && value <= 0.0) return;
        const double transformed = logY_ ? std::log10(value) : value;
        yMin = std::min(yMin, transformed);
        yMax = std::max(yMax, transformed);
    };

    if (mode_ == Mode::Bars) {
        for (int i = 0; i < bars_.size(); ++i) {
            includeX(static_cast<double>(i));
            includeY(bars_.at(i).value);
        }
        xMin = -0.5;
        xMax = std::max(0.5, static_cast<double>(bars_.size()) - 0.5);
    } else {
        for (const auto& item : series_) {
            const int count = std::min(item.x.size(), item.y.size());
            for (int i = 0; i < count; ++i) {
                includeX(item.x.at(i));
                includeY(item.y.at(i));
            }
        }
    }

    if (xMin > xMax) {
        xMin = 0.0;
        xMax = 1.0;
    }
    if (yMin > yMax) {
        yMin = 0.0;
        yMax = 1.0;
    }
    if (std::abs(xMax - xMin) < kEpsilon) {
        xMin -= 0.5;
        xMax += 0.5;
    }
    if (std::abs(yMax - yMin) < kEpsilon) {
        yMin -= 0.5;
        yMax += 0.5;
    }
    if (mode_ != Mode::Bars) {
        const double xPad = 0.03 * (xMax - xMin);
        const double yPad = 0.04 * (yMax - yMin);
        xMin -= xPad;
        xMax += xPad;
        yMin -= yPad;
        yMax += yPad;
    } else {
        const double yPad = 0.06 * (yMax - yMin);
        yMin -= yMin >= 0.0 ? 0.0 : yPad;
        yMax += yPad;
    }
}

double PlotWidget::mapX(double value, double min, double max, const QRectF& area) const {
    if (logX_) {
        if (value <= 0.0) return area.left();
        value = std::log10(value);
    }
    const double fraction = (value - min) / (max - min);
    return area.left() + fraction * area.width();
}

double PlotWidget::mapY(double value, double min, double max, const QRectF& area) const {
    if (logY_) {
        if (value <= 0.0) return area.bottom();
        value = std::log10(value);
    }
    const double fraction = (value - min) / (max - min);
    return area.bottom() - fraction * area.height();
}

void PlotWidget::drawBackground(QPainter& painter, const QRectF& area) {
    painter.fillRect(rect(), hsa::gui::palette().paper);
    painter.setPen(QPen(hsa::gui::palette().line, 1.0));
    painter.drawRect(rect().adjusted(0, 0, -1, -1));
    painter.fillRect(area, hsa::gui::palette().paper);

    if (!title_.isEmpty()) {
        painter.setPen(hsa::gui::palette().ink);
        painter.setFont(baseFont(10, true));
        painter.drawText(QRectF(12, 8, width() - 24, 24), Qt::AlignLeft | Qt::AlignVCenter,
                         title_);
    }
}

void PlotWidget::drawGridAndAxes(QPainter& painter, const QRectF& area, double xMin,
                                 double xMax, double yMin, double yMax) {
    painter.setFont(baseFont(8, false));
    const QFontMetrics metrics = painter.fontMetrics();
    painter.setPen(QPen(QColor(0xe3, 0xe9, 0xf0), 1.0));

    QVector<double> xTicks;
    QVector<double> yTicks;
    if (logX_) {
        for (int exponent : decadeTicks(xMin, xMax)) {
            xTicks.push_back(static_cast<double>(exponent));
        }
    } else {
        xTicks = niceTicks(xMin, xMax, mode_ == Mode::Bars ? 7 : 6);
    }
    if (logY_) {
        for (int exponent : decadeTicks(yMin, yMax)) {
            yTicks.push_back(static_cast<double>(exponent));
        }
    } else {
        yTicks = niceTicks(yMin, yMax, 6);
    }

    for (double tick : yTicks) {
        const double transformed = logY_ ? tick : tick;
        if (transformed < yMin - 1e-9 || transformed > yMax + 1e-9) continue;
        const double y = area.bottom() - (transformed - yMin) / (yMax - yMin) * area.height();
        painter.setPen(QPen(QColor(0xe8, 0xed, 0xf3), 1.0));
        painter.drawLine(QPointF(area.left(), y), QPointF(area.right(), y));
        painter.setPen(hsa::gui::palette().muted);
        const QString label = logY_ ? decadeLabel(static_cast<int>(std::lround(tick)))
                                    : axisTickLabel(tick);
        painter.drawText(QRectF(4, y - 9, area.left() - 10, 18),
                         Qt::AlignRight | Qt::AlignVCenter, label);
    }

    const bool bars = mode_ == Mode::Bars;
    for (int index = 0; index < xTicks.size(); ++index) {
        const double tick = xTicks.at(index);
        if (tick < xMin - 1e-9 || tick > xMax + 1e-9) continue;
        const double x = area.left() + (tick - xMin) / (xMax - xMin) * area.width();
        painter.setPen(QPen(QColor(0xee, 0xf2, 0xf6), 1.0));
        painter.drawLine(QPointF(x, area.top()), QPointF(x, area.bottom()));
        QString label;
        if (bars) {
            const int barIndex = static_cast<int>(std::lround(tick));
            if (barIndex < 0 || barIndex >= bars_.size()) continue;
            label = bars_.at(barIndex).label;
        } else if (logX_) {
            label = decadeLabel(static_cast<int>(std::lround(tick)));
        } else {
            label = axisTickLabel(tick);
        }
        painter.setPen(hsa::gui::palette().muted);
        const QRectF labelRect(x - 40, area.bottom() + 6, 80, 16);
        if (bars && metrics.horizontalAdvance(label) >
                        area.width() / std::max<qsizetype>(1, xTicks.size()) &&
            index % 2 != 0) {
            continue;
        }
        painter.drawText(labelRect, Qt::AlignHCenter | Qt::AlignTop, label);
    }

    painter.setPen(QPen(QColor(0x9a, 0xac, 0xc0), 1.2));
    painter.drawLine(QPointF(area.left(), area.bottom()), QPointF(area.right(), area.bottom()));
    painter.drawLine(QPointF(area.left(), area.top()), QPointF(area.left(), area.bottom()));

    if (!xLabel_.isEmpty()) {
        painter.setPen(hsa::gui::palette().muted);
        painter.setFont(baseFont(8, false));
        painter.drawText(QRectF(area.left(), height() - 24, area.width(), 18),
                         Qt::AlignHCenter | Qt::AlignVCenter, xLabel_);
    }
    if (!yLabel_.isEmpty()) {
        painter.save();
        painter.translate(14, area.center().y());
        painter.rotate(-90);
        painter.setPen(hsa::gui::palette().muted);
        painter.setFont(baseFont(8, false));
        painter.drawText(QRectF(-area.height() / 2.0, -9, area.height(), 18),
                         Qt::AlignHCenter | Qt::AlignVCenter, yLabel_);
        painter.restore();
    }
}

void PlotWidget::drawLegend(QPainter& painter, const QRectF& area) {
    if (mode_ != Mode::Lines || series_.isEmpty()) return;
    painter.setFont(baseFont(8, false));
    const QFontMetrics metrics = painter.fontMetrics();
    int width = 0;
    for (const auto& item : series_) {
        width = std::max(width, metrics.horizontalAdvance(item.name));
    }
    width += 34;
    const int rowHeight = 16;
    const int height = rowHeight * series_.size() + 10;
    QRectF box(area.right() - width - 8, area.top() + 8, width, height);
    if (box.width() > area.width() * 0.55) {
        box.setWidth(area.width() * 0.55);
    }
    painter.setPen(QPen(hsa::gui::palette().line, 1.0));
    painter.setBrush(QColor(255, 255, 255, 225));
    painter.drawRoundedRect(box, 2, 2);
    painter.setBrush(Qt::NoBrush);
    int y = static_cast<int>(box.top()) + 7;
    for (const auto& item : series_) {
        painter.setPen(QPen(item.color, 2.0));
        painter.drawLine(QPointF(box.left() + 8, y + 5), QPointF(box.left() + 24, y + 5));
        painter.setPen(hsa::gui::palette().ink);
        const QRectF textRect(box.left() + 30, y, box.width() - 34, rowHeight);
        painter.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter,
                         metrics.elidedText(item.name, Qt::ElideRight,
                                            static_cast<int>(textRect.width())));
        y += rowHeight;
    }
}

void PlotWidget::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);
    const QRectF area = plotArea();
    drawBackground(painter, area);

    if (mode_ == Mode::Empty) {
        painter.setPen(hsa::gui::palette().muted);
        painter.setFont(baseFont(9, false));
        painter.drawText(area, Qt::AlignCenter | Qt::TextWordWrap, emptyMessage_);
        return;
    }

    double xMin = 0.0;
    double xMax = 1.0;
    double yMin = 0.0;
    double yMax = 1.0;
    computeBounds(xMin, xMax, yMin, yMax);
    drawGridAndAxes(painter, area, xMin, xMax, yMin, yMax);

    painter.save();
    painter.setClipRect(area.adjusted(-1, -1, 1, 1));

    if (mode_ == Mode::Bars) {
        const int count = bars_.size();
        const double categoryWidth = area.width() / std::max(1, count);
        const double barWidth = std::max<qreal>(2.0, categoryWidth * 0.68);
        for (int i = 0; i < count; ++i) {
            const double value = bars_.at(i).value;
            if (!std::isfinite(value)) continue;
            if (logY_ && value <= 0.0) continue;
            const double x = mapX(static_cast<double>(i), xMin, xMax, area);
            const double y = mapY(value, yMin, yMax, area);
            QRectF bar(x - barWidth / 2.0, y, barWidth, area.bottom() - y);
            if (bar.height() < 1.0) bar.setHeight(1.0);
            painter.fillRect(bar, bars_.at(i).color);
        }
    } else {
        for (const auto& item : series_) {
            const int count = std::min(item.x.size(), item.y.size());
            QPainterPath path;
            bool started = false;
            for (int i = 0; i < count; ++i) {
                const double xValue = item.x.at(i);
                const double yValue = item.y.at(i);
                if (!std::isfinite(xValue) || !std::isfinite(yValue)) continue;
                if (logX_ && xValue <= 0.0) continue;
                if (logY_ && yValue <= 0.0) continue;
                const QPointF point(mapX(xValue, xMin, xMax, area),
                                    mapY(yValue, yMin, yMax, area));
                if (!started) {
                    path.moveTo(point);
                    started = true;
                } else {
                    path.lineTo(point);
                }
            }
            QPen pen(item.color, 1.7);
            if (item.dashed) pen.setStyle(Qt::DashLine);
            painter.setPen(pen);
            painter.setBrush(Qt::NoBrush);
            if (item.drawLine) painter.drawPath(path);
            if (item.drawPoints) {
                painter.setBrush(item.color);
                painter.setPen(QPen(Qt::white, 1.0));
                for (int i = 0; i < count; ++i) {
                    const double xValue = item.x.at(i);
                    const double yValue = item.y.at(i);
                    if (!std::isfinite(xValue) || !std::isfinite(yValue)) continue;
                    if (logX_ && xValue <= 0.0) continue;
                    if (logY_ && yValue <= 0.0) continue;
                    painter.drawEllipse(QPointF(mapX(xValue, xMin, xMax, area),
                                                mapY(yValue, yMin, yMax, area)),
                                        3.0, 3.0);
                }
            }
        }
    }
    painter.restore();
    drawLegend(painter, area);
}

} // namespace hsa::gui
