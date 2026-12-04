#pragma once

#include <QColor>
#include <QString>
#include <QVector>
#include <QWidget>

class QPainter;
class QRectF;

namespace hsa::gui {

struct PlotSeries {
    QString name;
    QColor color{0x1f, 0x4e, 0x79};
    QVector<double> x;
    QVector<double> y;
    bool drawPoints{false};
    bool drawLine{true};
    bool dashed{false};
};

struct PlotBar {
    QString label;
    double value{0.0};
    QColor color{0x1f, 0x4e, 0x79};
};

// Lightweight scientific plotting widget built on QPainter so the desktop
// application has no runtime charting dependency. The HTML report keeps using
// the vendored Plotly build for richer interactive charts.
class PlotWidget final : public QWidget {
public:
    explicit PlotWidget(QWidget* parent = nullptr);

    void setTitle(const QString& title);
    void setAxisTitles(const QString& x, const QString& y);
    void setSeries(const QVector<PlotSeries>& series, bool logX = false, bool logY = false);
    void setBars(const QVector<PlotBar>& bars, bool logY = false);
    void setEmptyMessage(const QString& message);
    void clear();

    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    enum class Mode { Empty, Lines, Bars };

    [[nodiscard]] QRectF plotArea() const;
    void computeBounds(double& xMin, double& xMax, double& yMin, double& yMax) const;
    [[nodiscard]] double mapX(double value, double min, double max,
                              const QRectF& area) const;
    [[nodiscard]] double mapY(double value, double min, double max,
                              const QRectF& area) const;
    void drawBackground(QPainter& painter, const QRectF& area);
    void drawGridAndAxes(QPainter& painter, const QRectF& area, double xMin, double xMax,
                         double yMin, double yMax);
    void drawLegend(QPainter& painter, const QRectF& area);

    Mode mode_{Mode::Empty};
    QString title_;
    QString xLabel_;
    QString yLabel_;
    QString emptyMessage_{QStringLiteral("No data to display.")};
    QVector<PlotSeries> series_;
    QVector<PlotBar> bars_;
    bool logX_{false};
    bool logY_{false};
};

} // namespace hsa::gui
