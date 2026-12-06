#include "gui/mesh_viewer.hpp"

#include <QDialogButtonBox>
#include <QFile>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QTextStream>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <set>
#include <unordered_map>
#include <vector>

namespace hsa::gui {
namespace {

struct Point3D {
    double x{0.0};
    double y{0.0};
    double z{0.0};
};

class MeshViewport final : public QWidget {
public:
    explicit MeshViewport(QWidget* parent = nullptr) : QWidget(parent) {
        setMinimumSize(720, 440);
        setMouseTracking(true);
    }

    bool load(const QString& path, QString* error) {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            *error = QStringLiteral("Cannot open mesh input: %1").arg(file.errorString());
            return false;
        }

        enum class Section { None, Nodes, Elements };
        Section section = Section::None;
        std::vector<long long> elementValues;
        QTextStream input(&file);
        while (!input.atEnd()) {
            const QString line = input.readLine().trimmed();
            if (line.isEmpty()) continue;
            if (line.startsWith(QLatin1Char('*'))) {
                const QString keyword = line.toUpper();
                if (keyword.startsWith(QStringLiteral("*NODE"))) {
                    section = Section::Nodes;
                    elementValues.clear();
                } else if (keyword.startsWith(QStringLiteral("*ELEMENT")) &&
                           keyword.contains(QStringLiteral("C3D20"))) {
                    section = Section::Elements;
                    elementValues.clear();
                } else {
                    section = Section::None;
                    elementValues.clear();
                }
                continue;
            }

            const QStringList fields = line.split(QLatin1Char(','), Qt::SkipEmptyParts);
            if (section == Section::Nodes) {
                if (fields.size() < 4) continue;
                bool tagOk = false;
                bool xOk = false;
                bool yOk = false;
                bool zOk = false;
                const long long tag = fields[0].trimmed().toLongLong(&tagOk);
                const Point3D point{fields[1].trimmed().toDouble(&xOk),
                                    fields[2].trimmed().toDouble(&yOk),
                                    fields[3].trimmed().toDouble(&zOk)};
                if (tagOk && xOk && yOk && zOk && std::isfinite(point.x) &&
                    std::isfinite(point.y) && std::isfinite(point.z)) {
                    nodes_[tag] = point;
                }
            } else if (section == Section::Elements) {
                for (const QString& field : fields) {
                    bool ok = false;
                    const long long value = field.trimmed().toLongLong(&ok);
                    if (!ok) {
                        elementValues.clear();
                        break;
                    }
                    elementValues.push_back(value);
                }
                while (elementValues.size() >= 21) {
                    addElementEdges(elementValues.data());
                    elementValues.erase(elementValues.begin(), elementValues.begin() + 21);
                    ++elementCount_;
                }
            }
        }

        if (nodes_.empty() || edges_.empty()) {
            *error = QStringLiteral(
                "No C3D20R mesh was found. Open a CalculiX input deck containing *NODE and "
                "*ELEMENT, TYPE=C3D20R sections.");
            return false;
        }
        Point3D minimum{std::numeric_limits<double>::max(),
                        std::numeric_limits<double>::max(),
                        std::numeric_limits<double>::max()};
        Point3D maximum{std::numeric_limits<double>::lowest(),
                        std::numeric_limits<double>::lowest(),
                        std::numeric_limits<double>::lowest()};
        for (const auto& entry : nodes_) {
            minimum.x = std::min(minimum.x, entry.second.x);
            minimum.y = std::min(minimum.y, entry.second.y);
            minimum.z = std::min(minimum.z, entry.second.z);
            maximum.x = std::max(maximum.x, entry.second.x);
            maximum.y = std::max(maximum.y, entry.second.y);
            maximum.z = std::max(maximum.z, entry.second.z);
        }
        center_ = {(minimum.x + maximum.x) / 2.0,
                   (minimum.y + maximum.y) / 2.0,
                   (minimum.z + maximum.z) / 2.0};
        update();
        return true;
    }

    std::size_t nodeCount() const { return nodes_.size(); }
    std::size_t elementCount() const { return elementCount_; }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.fillRect(rect(), palette().color(QPalette::Base));

        std::unordered_map<long long, QPointF> projected;
        projected.reserve(edges_.size());
        double minX = std::numeric_limits<double>::max();
        double maxX = std::numeric_limits<double>::lowest();
        double minY = std::numeric_limits<double>::max();
        double maxY = std::numeric_limits<double>::lowest();

        for (const auto& edge : edges_) {
            for (const long long tag : {edge.first, edge.second}) {
                if (projected.find(tag) != projected.end()) continue;
                const auto pointIt = nodes_.find(tag);
                if (pointIt == nodes_.end()) continue;
                const QPointF point = project(pointIt->second);
                projected.emplace(tag, point);
                minX = std::min(minX, point.x());
                maxX = std::max(maxX, point.x());
                minY = std::min(minY, point.y());
                maxY = std::max(maxY, point.y());
            }
        }
        if (projected.empty()) return;

        const double rangeX = std::max(maxX - minX, 1.0);
        const double rangeY = std::max(maxY - minY, 1.0);
        const double scale = std::min((width() - 48.0) / rangeX,
                                      (height() - 48.0) / rangeY);
        const QPointF center((minX + maxX) / 2.0, (minY + maxY) / 2.0);
        const QPointF screenCenter(width() / 2.0, height() / 2.0);
        auto toScreen = [&](const QPointF& point) {
            return QPointF(screenCenter.x() + (point.x() - center.x()) * scale,
                           screenCenter.y() - (point.y() - center.y()) * scale);
        };

        QColor edgeColor = palette().color(QPalette::Highlight);
        edgeColor = palette().color(QPalette::Base).lightness() < 128
                        ? edgeColor.lighter(165)
                        : edgeColor.darker(145);
        edgeColor.setAlpha(140);
        QPen pen(edgeColor);
        pen.setWidthF(0.45);
        painter.setPen(pen);
        for (const auto& edge : edges_) {
            const auto first = projected.find(edge.first);
            const auto second = projected.find(edge.second);
            if (first != projected.end() && second != projected.end()) {
                painter.drawLine(toScreen(first->second), toScreen(second->second));
            }
        }
    }

    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton) {
            lastMousePosition_ = event->pos();
            event->accept();
            return;
        }
        QWidget::mousePressEvent(event);
    }

    void mouseMoveEvent(QMouseEvent* event) override {
        if (event->buttons() & Qt::LeftButton) {
            const QPoint delta = event->pos() - lastMousePosition_;
            lastMousePosition_ = event->pos();
            yaw_ += static_cast<double>(delta.x()) * 0.01;
            pitch_ = std::clamp(pitch_ + static_cast<double>(delta.y()) * 0.01,
                                -1.45, 1.45);
            update();
            event->accept();
            return;
        }
        QWidget::mouseMoveEvent(event);
    }

private:
    void addElementEdges(const long long* values) {
        static constexpr std::array<std::array<int, 2>, 12> cornerEdges{{
            {{0, 1}}, {{1, 2}}, {{2, 3}}, {{3, 0}},
            {{4, 5}}, {{5, 6}}, {{6, 7}}, {{7, 4}},
            {{0, 4}}, {{1, 5}}, {{2, 6}}, {{3, 7}},
        }};
        for (const auto& edge : cornerEdges) {
            long long first = values[edge[0] + 1];
            long long second = values[edge[1] + 1];
            if (second < first) std::swap(first, second);
            edges_.emplace(first, second);
        }
    }

    QPointF project(const Point3D& point) const {
        const double x = point.x - center_.x;
        const double y = point.y - center_.y;
        const double z = point.z - center_.z;
        const double rotatedX = x * std::cos(yaw_) - y * std::sin(yaw_);
        const double rotatedY = x * std::sin(yaw_) + y * std::cos(yaw_);
        const double projectedY = rotatedY * std::sin(pitch_) - z * std::cos(pitch_);
        return QPointF(rotatedX, projectedY);
    }

    std::unordered_map<long long, Point3D> nodes_;
    std::set<std::pair<long long, long long>> edges_;
    std::size_t elementCount_{0};
    Point3D center_;
    QPoint lastMousePosition_;
    double yaw_{0.65};
    double pitch_{0.65};
};

} // namespace

MeshViewerDialog::MeshViewerDialog(const QString& inputDeck, QWidget* parent)
    : QDialog(parent) {
    setWindowTitle(QStringLiteral("3D FEA mesh"));
    resize(900, 600);

    auto* layout = new QVBoxLayout(this);
    auto* details = new QLabel(
        QStringLiteral("%1<br>Drag with the left mouse button to rotate the wireframe.")
            .arg(inputDeck.toHtmlEscaped()),
        this);
    details->setTextFormat(Qt::RichText);
    details->setWordWrap(true);
    layout->addWidget(details);

    auto* viewport = new MeshViewport(this);
    QString error;
    if (viewport->load(inputDeck, &error)) {
        details->setText(
            QStringLiteral("%1 | %2 nodes | %3 quadratic hexahedra<br>"
                           "Drag with the left mouse button to rotate the wireframe.")
                .arg(inputDeck.toHtmlEscaped())
                .arg(static_cast<qulonglong>(viewport->nodeCount()))
                .arg(static_cast<qulonglong>(viewport->elementCount())));
        layout->addWidget(viewport, 1);
    } else {
        delete viewport;
        auto* message = new QLabel(error, this);
        message->setWordWrap(true);
        layout->addWidget(message, 1);
    }

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}

} // namespace hsa::gui
