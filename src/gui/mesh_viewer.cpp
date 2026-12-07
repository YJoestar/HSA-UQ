#include "gui/mesh_viewer.hpp"

#include <QOpenGLShaderProgram>
#include <QOpenGLBuffer>
#include <QOpenGLVertexArrayObject>
#include <QPainter>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QKeyEvent>
#include <QVector3D>
#include <QMatrix4x4>
#include <QQuaternion>
#include <QColor>
#include <QComboBox>
#include <QCheckBox>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QMessageBox>
#include <QFile>
#include <QTextStream>
#include <QSurfaceFormat>
#include <QDebug>
#include <QFutureWatcher>
#include <QtConcurrent/QtConcurrent>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <set>
#include <unordered_map>
#include <unordered_set>

namespace hsa::gui {
namespace {

QColor stressToColorJet(double t) {
    t = std::clamp(t, 0.0, 1.0);
    double r, g, b;
    if (t < 0.125) {
        r = 0; g = 0; b = 0.5 + 4 * t;
    } else if (t < 0.375) {
        r = 0; g = 4 * (t - 0.125); b = 1;
    } else if (t < 0.625) {
        r = 4 * (t - 0.375); g = 1; b = 1 - 4 * (t - 0.375);
    } else if (t < 0.875) {
        r = 1; g = 1 - 4 * (t - 0.625); b = 0;
    } else {
        r = 1 - 4 * (t - 0.875); g = 0; b = 0;
    }
    return QColor(std::lround(r * 255), std::lround(g * 255), std::lround(b * 255));
}

// C3D20/C3D20R corner-node face definitions (0-indexed into connectivity array)
constexpr int kFaceCorners[6][4] = {
    {0, 1, 2, 3},   // bottom face: nodes 1-4
    {4, 5, 6, 7},   // top face: nodes 5-8
    {0, 4, 5, 1},   // side face: nodes 1,5,6,2
    {1, 5, 6, 2},   // side face: nodes 2,6,7,3
    {2, 6, 7, 3},   // side face: nodes 3,7,8,4
    {3, 7, 4, 0},   // side face: nodes 4,8,5,1
};

// Hex element edges (12 edges, 0-indexed into connectivity array)
constexpr int kHexEdges[12][2] = {
    {0, 1}, {1, 2}, {2, 3}, {3, 0},  // bottom
    {4, 5}, {5, 6}, {6, 7}, {7, 4},  // top
    {0, 4}, {1, 5}, {2, 6}, {3, 7},  // vertical
};

bool isSupportedHex(const FEAElement& elem) {
    return (elem.type == 4 && elem.connectivity.size() >= 20) ||
           (elem.type == 0 && elem.connectivity.size() >= 8);
}

bool isSupportedElement(const FEAElement& elem) {
    return elem.connectivity.size() >= 4;
}

// Element edge definitions for common element types
// Tetrahedron C3D4: 6 edges
constexpr int kTetEdges[6][2] = {
    {0, 1}, {0, 2}, {0, 3}, {1, 2}, {1, 3}, {2, 3}
};

// Triangular face definitions for tetrahedron (4 faces)
constexpr int kTetFaces[4][3] = {
    {0, 1, 2}, {0, 1, 3}, {0, 2, 3}, {1, 2, 3}
};

} // namespace

// ---------------------------------------------------------------------------
// FeaViewport
// ---------------------------------------------------------------------------

FeaViewport::FeaViewport(QWidget* parent)
    : QOpenGLWidget(parent) {
    setMinimumSize(720, 440);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);

    QSurfaceFormat format;
    format.setVersion(3, 3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setDepthBufferSize(24);
    setFormat(format);

    cameraPosition_ = QVector3D(1.0, 1.0, 1.0);
    cameraTarget_ = QVector3D(0, 0, 0);
    cameraUp_ = QVector3D(0, 0, 1);
}

FeaViewport::~FeaViewport() {
    makeCurrent();
    vbo_.destroy();
    ebo_.destroy();
    vao_.destroy();
    delete program_;
    program_ = nullptr;
    doneCurrent();
}

bool FeaViewport::loadFrd(const QString& frdPath, QString* error) {
    FEAExecutionService svc;
    auto result = svc.parseFrdFull(frdPath.toStdString());
    if (!result) {
        if (error) *error = QString::fromStdString(result.error().message);
        return false;
    }
    applyResultData(std::move(result.value()));
    return true;
}

void FeaViewport::setResultData(FEAResultData data) {
    applyResultData(std::move(data));
}

void FeaViewport::applyResultData(FEAResultData data) {
    resultData_ = std::move(data);
    hasResults_ = true;

    buildSurfaceTriangles();
    buildElementEdges();
    // Upload to GPU if an OpenGL context is already available (e.g. async
    // .frd callback runs after initializeGL()). If not (synchronous .inp
    // load in the dialog constructor), initializeGL() will call
    // rebuildBuffers() once the context exists.
    if (QOpenGLContext* ctx = context(); ctx && ctx->isValid()) {
        rebuildBuffers();
    }

    bboxMin_ = QVector3D(std::numeric_limits<double>::max(),
                         std::numeric_limits<double>::max(),
                         std::numeric_limits<double>::max());
    bboxMax_ = QVector3D(std::numeric_limits<double>::lowest(),
                         std::numeric_limits<double>::lowest(),
                         std::numeric_limits<double>::lowest());

    for (const auto& [id, node] : resultData_.nodes) {
        bboxMin_.setX(std::min(bboxMin_.x(), static_cast<float>(node.x)));
        bboxMin_.setY(std::min(bboxMin_.y(), static_cast<float>(node.y)));
        bboxMin_.setZ(std::min(bboxMin_.z(), static_cast<float>(node.z)));
        bboxMax_.setX(std::max(bboxMax_.x(), static_cast<float>(node.x)));
        bboxMax_.setY(std::max(bboxMax_.y(), static_cast<float>(node.y)));
        bboxMax_.setZ(std::max(bboxMax_.z(), static_cast<float>(node.z)));
    }
    bboxCenter_ = (bboxMin_ + bboxMax_) * 0.5;
    cameraTarget_ = bboxCenter_;
    bboxDiagonal_ = (bboxMax_ - bboxMin_).length();
    if (bboxDiagonal_ < 1e-9) bboxDiagonal_ = 1.0;

    if (resultData_.hasStress()) {
        scalarMin_ = resultData_.stressMinVonMises();
        scalarMax_ = resultData_.stressMaxVonMises();
        scalarLabel_ = "Von Mises Stress";
        scalarUnits_ = "MPa";
    } else {
        scalarMin_ = 0.0;
        scalarMax_ = 1.0;
        scalarLabel_ = "No stress data";
        scalarUnits_ = "";
    }

    resetCamera();
    emit resultsLoaded(true);
}

bool FeaViewport::loadInp(const QString& inpPath, QString* error) {
    QFile file(inpPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (error) *error = QString("Cannot open: %1").arg(file.errorString());
        return false;
    }

    FEAResultData data;
    enum class Section { None, Nodes, Elements };
    Section section = Section::None;
    int elementType = 0;
    int currentElementId = -1;
    std::vector<int> currentConnectivity;

    auto flushElement = [&]() {
        int expectedNodes = (elementType == 4) ? 20 : (elementType == 1) ? 4 : 8;
        if (currentElementId >= 0 &&
            static_cast<int>(currentConnectivity.size()) >= expectedNodes) {
            FEAElement elem;
            elem.id = currentElementId;
            elem.type = elementType;
            elem.connectivity.assign(currentConnectivity.begin(),
                                     currentConnectivity.begin() + expectedNodes);
            data.elements[currentElementId] = std::move(elem);
        }
        currentElementId = -1;
        currentConnectivity.clear();
    };

    QTextStream in(&file);
    while (!in.atEnd()) {
        QString qline = in.readLine().trimmed();
        if (qline.isEmpty() || qline.startsWith("**")) continue;

        if (qline.startsWith("*NODE", Qt::CaseInsensitive)) {
            flushElement();
            section = Section::Nodes;
            continue;
        }
        if (qline.startsWith("*ELEMENT", Qt::CaseInsensitive)) {
            flushElement();
            section = Section::Elements;
            elementType =
                (qline.contains("C3D20R", Qt::CaseInsensitive) ||
                 qline.contains("C3D20", Qt::CaseInsensitive)) ? 4 :
                (qline.contains("C3D4", Qt::CaseInsensitive)) ? 1 : 0;
            continue;
        }
        if (qline.startsWith("*")) {
            flushElement();
            section = Section::None;
            continue;
        }

        switch (section) {
        case Section::Nodes: {
            auto parts = qline.split(',', Qt::SkipEmptyParts);
            if (parts.size() >= 4) {
                bool ok = false;
                int id = parts[0].trimmed().toInt(&ok);
                if (!ok) break;
                double x = parts[1].trimmed().toDouble(&ok);
                if (!ok) break;
                double y = parts[2].trimmed().toDouble(&ok);
                if (!ok) break;
                double z = parts[3].trimmed().toDouble(&ok);
                if (!ok) break;
                FEANode n;
                n.id = id;
                n.x = x;
                n.y = y;
                n.z = z;
                data.nodes[id] = n;
            }
            break;
        }
        case Section::Elements: {
            auto parts = qline.split(',', Qt::SkipEmptyParts);
            if (parts.isEmpty()) break;
            bool ok = false;
            int firstNum = parts[0].trimmed().toInt(&ok);
            if (!ok) break;

            if (currentElementId < 0) {
                currentElementId = firstNum;
                for (int i = 1; i < parts.size(); ++i) {
                    int node = parts[i].trimmed().toInt(&ok);
                    if (ok) currentConnectivity.push_back(node);
                }
            } else {
                for (const auto& part : parts) {
                    int node = part.trimmed().toInt(&ok);
                    if (ok) currentConnectivity.push_back(node);
                }
            }

            int expectedNodes = (elementType == 4) ? 20 : (elementType == 1) ? 4 : 8;
            if (static_cast<int>(currentConnectivity.size()) >= expectedNodes) {
                flushElement();
            }
            break;
        }
        default:
            break;
        }
    }
    flushElement();

    if (data.nodes.empty()) {
        if (error) *error = "No nodes found in .inp file";
        return false;
    }

    applyResultData(std::move(data));
    return true;
}

void FeaViewport::setMode(Mode m) {
    mode_ = m;
    updateScalarColors();
    update();
    emit modeChanged(static_cast<int>(m));
}

void FeaViewport::setDeformationScale(double s) {
    deformationScale_ = s;
    updateScalarColors();
    update();
}

void FeaViewport::setShowEdges(bool e) {
    showEdges_ = e;
    update();
}

void FeaViewport::setWireframe(bool w) {
    wireframe_ = w;
    update();
}

void FeaViewport::resetCamera() {
    rotation_ = QQuaternion::fromAxisAndAngle(QVector3D(1, 0, 0), -35.0)
              * QQuaternion::fromAxisAndAngle(QVector3D(0, 0, 1), -45.0);
    cameraDistance_ = bboxDiagonal_ * 1.8;
    cameraPosition_ = cameraTarget_ + rotation_ * QVector3D(0, 0, cameraDistance_);
    cameraUp_ = QVector3D(0, 0, 1);
    update();
}

void FeaViewport::fitModel() {
    resetCamera();
}

void FeaViewport::setIsometric() {
    rotation_ = QQuaternion::fromAxisAndAngle(QVector3D(1, 0, 0), -35.0)
              * QQuaternion::fromAxisAndAngle(QVector3D(0, 0, 1), -45.0);
    cameraPosition_ = cameraTarget_ + rotation_ * QVector3D(0, 0, cameraDistance_);
    cameraUp_ = QVector3D(0, 0, 1);
    update();
}

void FeaViewport::setTopView() {
    rotation_ = QQuaternion::fromAxisAndAngle(QVector3D(1, 0, 0), -90.0);
    cameraPosition_ = cameraTarget_ + rotation_ * QVector3D(0, 0, cameraDistance_);
    cameraUp_ = QVector3D(0, 1, 0);
    update();
}

void FeaViewport::setFrontView() {
    rotation_ = QQuaternion::fromAxisAndAngle(QVector3D(1, 0, 0), 0.0)
              * QQuaternion::fromAxisAndAngle(QVector3D(0, 0, 1), 0.0);
    cameraPosition_ = cameraTarget_ + rotation_ * QVector3D(0, 0, cameraDistance_);
    cameraUp_ = QVector3D(0, 0, 1);
    update();
}

void FeaViewport::setSideView() {
    rotation_ = QQuaternion::fromAxisAndAngle(QVector3D(1, 0, 0), -90.0)
              * QQuaternion::fromAxisAndAngle(QVector3D(0, 0, 1), 90.0);
    cameraPosition_ = cameraTarget_ + rotation_ * QVector3D(0, 0, cameraDistance_);
    cameraUp_ = QVector3D(0, 0, 1);
    update();
}

void FeaViewport::buildSurfaceTriangles() {
    vertices_.clear();
    indices_.clear();
    nodeToVertex_.clear();

    if (!resultData_.hasElements() || resultData_.elements.empty()) return;

    // Face key: sorted node IDs of a quad face
    struct FaceKey {
        int nodes[4];
        bool operator==(const FaceKey& o) const {
            for (int i = 0; i < 4; ++i)
                if (nodes[i] != o.nodes[i]) return false;
            return true;
        }
    };

    struct FaceKeyHash {
        std::size_t operator()(const FaceKey& k) const noexcept {
            std::size_t h = 0;
            for (int i = 0; i < 4; ++i)
                h ^= std::hash<int>{}(k.nodes[i]) + 0x9e3779b9 + (h << 6) + (h >> 2);
            return h;
        }
    };

    // First pass: count face occurrences
    std::unordered_map<FaceKey, int, FaceKeyHash> faceCount;
    faceCount.reserve(resultData_.elementCount() * 6);

    for (const auto& [elemId, elem] : resultData_.elements) {
        if (!isSupportedHex(elem)) continue;
        const auto& conn = elem.connectivity;

        for (int f = 0; f < 6; ++f) {
            FaceKey key;
            for (int c = 0; c < 4; ++c)
                key.nodes[c] = conn[kFaceCorners[f][c]];
            // Sort for canonical key
            for (int i = 0; i < 3; ++i)
                for (int j = i + 1; j < 4; ++j)
                    if (key.nodes[i] > key.nodes[j]) std::swap(key.nodes[i], key.nodes[j]);
            faceCount[key]++;
        }
    }

    // Second pass: add boundary faces
    double vmin = scalarMin_, vmax = scalarMax_;
    if (vmax - vmin < 1e-12) vmax = vmin + 1.0;

    auto getScalar = [&](int nodeId, double& scalar) -> bool {
        scalar = 0.5;
        switch (mode_) {
            case Mode::VonMises:
            case Mode::MeshWithStress: {
                auto sit = resultData_.stresses.find(nodeId);
                if (sit == resultData_.stresses.end()) return false;
                scalar = sit->second.vonMisesMPa();
                return true;
            }
            case Mode::DisplacementMagnitude:
            case Mode::DisplacementComponents:
            case Mode::Deformed: {
                auto dit = resultData_.displacements.find(nodeId);
                if (dit == resultData_.displacements.end()) return false;
                scalar = dit->second.magnitude();
                return true;
            }
            case Mode::Sxx: {
                auto sit = resultData_.stresses.find(nodeId);
                if (sit == resultData_.stresses.end()) return false;
                scalar = sit->second.s11_mpa;
                return true;
            }
            case Mode::Syy: {
                auto sit = resultData_.stresses.find(nodeId);
                if (sit == resultData_.stresses.end()) return false;
                scalar = sit->second.s22_mpa;
                return true;
            }
            case Mode::Szz: {
                auto sit = resultData_.stresses.find(nodeId);
                if (sit == resultData_.stresses.end()) return false;
                scalar = sit->second.s33_mpa;
                return true;
            }
            case Mode::Sxy: {
                auto sit = resultData_.stresses.find(nodeId);
                if (sit == resultData_.stresses.end()) return false;
                scalar = sit->second.s12_mpa;
                return true;
            }
            case Mode::Syz: {
                auto sit = resultData_.stresses.find(nodeId);
                if (sit == resultData_.stresses.end()) return false;
                scalar = sit->second.s23_mpa;
                return true;
            }
            case Mode::Sxz: {
                auto sit = resultData_.stresses.find(nodeId);
                if (sit == resultData_.stresses.end()) return false;
                scalar = sit->second.s13_mpa;
                return true;
            }
            default:
                return true; // neutral 0.5
        }
    };

    auto addVertex = [&](int nodeId, const QVector3D& pos) -> int {
        auto it = nodeToVertex_.find(nodeId);
        if (it != nodeToVertex_.end()) return it->second;

        bool neutralMode = (mode_ == Mode::Geometry || mode_ == Mode::Mesh ||
                            mode_ == Mode::Surface);
        double scalar = 0.5;
        bool hasData = !neutralMode && getScalar(nodeId, scalar);
        double t = 0.5;
        if (hasData && vmax > vmin) t = (scalar - vmin) / (vmax - vmin);
        t = std::clamp(t, 0.0, 1.0);

        QColor c;
        if (neutralMode || !hasData) {
            c = QColor(192, 192, 192); // neutral gray for geometry-only or no-data
        } else {
            c = stressToColorJet(t);
        }

        Vertex v;
        v.position = pos;
        v.color = QVector3D(c.redF(), c.greenF(), c.blueF());
        v.nodeId = nodeId;
        v.displacementScale = 0.0f;

        auto dit = resultData_.displacements.find(nodeId);
        if (dit != resultData_.displacements.end()) {
            v.displacementScale = static_cast<float>(dit->second.magnitude());
        }

        int idx = static_cast<int>(vertices_.size());
        vertices_.push_back(v);
        nodeToVertex_[nodeId] = idx;
        return idx;
    };

    for (const auto& [elemId, elem] : resultData_.elements) {
        if (!isSupportedHex(elem)) continue;
        const auto& conn = elem.connectivity;

        bool deformed = (mode_ == Mode::Deformed);

        for (int f = 0; f < 6; ++f) {
            FaceKey key;
            for (int c = 0; c < 4; ++c)
                key.nodes[c] = conn[kFaceCorners[f][c]];
            for (int i = 0; i < 3; ++i)
                for (int j = i + 1; j < 4; ++j)
                    if (key.nodes[i] > key.nodes[j]) std::swap(key.nodes[i], key.nodes[j]);

            if (faceCount[key] != 1) continue;

            int cornerIds[4];
            QVector3D cornerPos[4];
            bool allFound = true;
            for (int c = 0; c < 4; ++c) {
                cornerIds[c] = conn[kFaceCorners[f][c]];
                auto nit = resultData_.nodes.find(cornerIds[c]);
                if (nit == resultData_.nodes.end()) { allFound = false; break; }
                cornerPos[c] = QVector3D(nit->second.x, nit->second.y, nit->second.z);
            }
            if (!allFound) continue;

            QVector3D defPos[4];
            for (int c = 0; c < 4; ++c) {
                defPos[c] = cornerPos[c];
                if (deformed) {
                    auto dit = resultData_.displacements.find(cornerIds[c]);
                    if (dit != resultData_.displacements.end()) {
                        defPos[c].setX(defPos[c].x() + dit->second.ux * deformationScale_);
                        defPos[c].setY(defPos[c].y() + dit->second.uy * deformationScale_);
                        defPos[c].setZ(defPos[c].z() + dit->second.uz * deformationScale_);
                    }
                }
            }

            // Two triangles per quad
            int triVerts[2][3] = {{0, 1, 2}, {0, 2, 3}};
            for (int tri = 0; tri < 2; ++tri) {
                for (int cv = 0; cv < 3; ++cv) {
                    int c = triVerts[tri][cv];
                    int vidx = addVertex(cornerIds[c], defPos[c]);
                    indices_.push_back(static_cast<unsigned int>(vidx));
                }
            }
        }
    }

    // === Tetrahedral element surface rendering ===
    // Extract boundary faces from C3D4 tets and render as triangles
    {
        struct TetFaceKey {
            int nodes[3];
            bool operator==(const TetFaceKey& o) const {
                for (int i = 0; i < 3; ++i)
                    if (nodes[i] != o.nodes[i]) return false;
                return true;
            }
        };
        struct TetFaceKeyHash {
            std::size_t operator()(const TetFaceKey& k) const noexcept {
                std::size_t h = 0;
                for (int i = 0; i < 3; ++i)
                    h ^= std::hash<int>{}(k.nodes[i]) + 0x9e3779b9 + (h << 6) + (h >> 2);
                return h;
            }
        };

        std::unordered_map<TetFaceKey, int, TetFaceKeyHash> tetFaceCount;
        for (const auto& [elemId, elem] : resultData_.elements) {
            if (!isSupportedElement(elem)) continue;
            const auto& conn = elem.connectivity;
            if (conn.size() < 4 || (elem.type == 4 && conn.size() >= 20)) continue;
            if (conn.size() >= 8) continue; // hex, not tet

            // C3D4 tetrahedron: 4 triangular faces
            for (int f = 0; f < 4; ++f) {
                TetFaceKey key;
                for (int c = 0; c < 3; ++c)
                    key.nodes[c] = conn[kTetFaces[f][c]];
                // Sort for canonical key
                for (int i = 0; i < 2; ++i)
                    for (int j = i + 1; j < 3; ++j)
                        if (key.nodes[i] > key.nodes[j]) std::swap(key.nodes[i], key.nodes[j]);
                tetFaceCount[key]++;
            }
        }

        bool deformed = (mode_ == Mode::Deformed);
        for (const auto& [elemId, elem] : resultData_.elements) {
            if (!isSupportedElement(elem)) continue;
            const auto& conn = elem.connectivity;
            if (conn.size() < 4 || (elem.type == 4 && conn.size() >= 20)) continue;
            if (conn.size() >= 8) continue; // hex, not tet

            for (int f = 0; f < 4; ++f) {
                TetFaceKey key;
                for (int c = 0; c < 3; ++c)
                    key.nodes[c] = conn[kTetFaces[f][c]];
                for (int i = 0; i < 2; ++i)
                    for (int j = i + 1; j < 3; ++j)
                        if (key.nodes[i] > key.nodes[j]) std::swap(key.nodes[i], key.nodes[j]);

                if (tetFaceCount[key] != 1) continue;

                int cornerIds[3];
                QVector3D cornerPos[3];
                bool allFound = true;
                for (int c = 0; c < 3; ++c) {
                    cornerIds[c] = conn[kTetFaces[f][c]];
                    auto nit = resultData_.nodes.find(cornerIds[c]);
                    if (nit == resultData_.nodes.end()) { allFound = false; break; }
                    cornerPos[c] = QVector3D(nit->second.x, nit->second.y, nit->second.z);
                }
                if (!allFound) continue;

                QVector3D defPos[3];
                for (int c = 0; c < 3; ++c) {
                    defPos[c] = cornerPos[c];
                    if (deformed) {
                        auto dit = resultData_.displacements.find(cornerIds[c]);
                        if (dit != resultData_.displacements.end()) {
                            defPos[c].setX(defPos[c].x() + dit->second.ux * deformationScale_);
                            defPos[c].setY(defPos[c].y() + dit->second.uy * deformationScale_);
                            defPos[c].setZ(defPos[c].z() + dit->second.uz * deformationScale_);
                        }
                    }
                }

                // One triangle per tet face
                for (int cv = 0; cv < 3; ++cv) {
                    int vidx = addVertex(cornerIds[cv], defPos[cv]);
                    indices_.push_back(static_cast<unsigned int>(vidx));
                }
            }
        }
    }

    // Compute normals
    std::vector<QVector3D> normals(vertices_.size(), QVector3D(0, 0, 0));
    for (size_t i = 0; i + 2 < indices_.size(); i += 3) {
        int i0 = indices_[i], i1 = indices_[i + 1], i2 = indices_[i + 2];
        QVector3D v0 = vertices_[i0].position;
        QVector3D v1 = vertices_[i1].position;
        QVector3D v2 = vertices_[i2].position;
        QVector3D n = QVector3D::crossProduct(v1 - v0, v2 - v0);
        if (n.length() > 1e-12) n.normalize();
        normals[i0] += n; normals[i1] += n; normals[i2] += n;
    }
    for (size_t i = 0; i < vertices_.size(); ++i) {
        if (normals[i].length() > 1e-12) normals[i].normalize();
        vertices_[i].normal = normals[i];
    }
}

void FeaViewport::buildElementEdges() {
    edgeIndices_.clear();
    if (resultData_.elements.empty()) return;

    std::set<std::pair<int, int>> uniqueEdges;
    for (const auto& [elemId, elem] : resultData_.elements) {
        if (!isSupportedElement(elem)) continue;
        const auto& conn = elem.connectivity;

        if (elem.type == 4 && conn.size() >= 20) {
            // C3D20R: quadratic hexahedron - 12 edges on the corner nodes
            for (int e = 0; e < 12; ++e) {
                int a = conn[kHexEdges[e][0]];
                int b = conn[kHexEdges[e][1]];
                if (a > b) std::swap(a, b);
                uniqueEdges.insert({a, b});
            }
        } else if (conn.size() >= 8) {
            // C3D8: linear hexahedron - 12 edges
            for (int e = 0; e < 12; ++e) {
                int a = conn[kHexEdges[e][0]];
                int b = conn[kHexEdges[e][1]];
                if (a > b) std::swap(a, b);
                uniqueEdges.insert({a, b});
            }
        } else if (conn.size() >= 4) {
            // C3D4: linear tetrahedron - 6 edges
            for (int e = 0; e < 6; ++e) {
                int a = conn[kTetEdges[e][0]];
                int b = conn[kTetEdges[e][1]];
                if (a > b) std::swap(a, b);
                uniqueEdges.insert({a, b});
            }
        }
    }

    for (const auto& edge : uniqueEdges) {
        auto it1 = nodeToVertex_.find(edge.first);
        auto it2 = nodeToVertex_.find(edge.second);
        if (it1 == nodeToVertex_.end() || it2 == nodeToVertex_.end()) continue;
        edgeIndices_.push_back(static_cast<unsigned int>(it1->second));
        edgeIndices_.push_back(static_cast<unsigned int>(it2->second));
    }
}

void FeaViewport::rebuildBuffers() {
    if (!vao_.isCreated() || !vbo_.isCreated() || !ebo_.isCreated()) return;

    vao_.bind();
    vbo_.bind();
    vbo_.allocate(vertices_.data(), vertices_.size() * sizeof(Vertex));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<const void*>(offsetof(Vertex, position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<const void*>(offsetof(Vertex, normal)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<const void*>(offsetof(Vertex, color)));
    vbo_.release();

    std::vector<unsigned int> allIndices = indices_;
    allIndices.insert(allIndices.end(), edgeIndices_.begin(), edgeIndices_.end());
    ebo_.bind();
    ebo_.allocate(allIndices.data(), allIndices.size() * sizeof(unsigned int));

    vao_.release();
    ebo_.release();
}

void FeaViewport::updateScalarColors() {
    buildSurfaceTriangles();
    rebuildBuffers();
    update();
}

void FeaViewport::drawScalarBar(QPainter* painter) {
    if (!hasResults_) return;

    int w = width(), h = height();
    int barW = 200, barH = 18;
    int x = w - barW - 20;
    int y = h - barH - 60;

    painter->fillRect(x, y, barW, barH, QColor(0, 0, 0, 180));

    int steps = 100;
    for (int i = 0; i < steps; ++i) {
        double t = static_cast<double>(i) / (steps - 1);
        QColor c = stressToColorJet(t);
        painter->fillRect(x + i * barW / steps, y, barW / steps + 1, barH, c);
    }

    painter->setPen(QPen(Qt::white, 1));
    painter->drawRect(x, y, barW, barH);

    painter->setPen(Qt::white);
    QFont font = painter->font();
    font.setPointSize(8);
    painter->setFont(font);
    painter->drawText(x, y - 5, QString("%1 [%2]").arg(scalarLabel_).arg(scalarUnits_));
    painter->drawText(x, y + barH + 12, QString::number(scalarMax_, 'g', 3));
    painter->drawText(x + barW - 40, y + barH + 12, QString::number(scalarMin_, 'g', 3));
}

void FeaViewport::drawInfoOverlay(QPainter* painter) {
    if (!hasResults_) return;

    QFont font = painter->font();
    font.setPointSize(9);
    painter->setFont(font);
    painter->setPen(Qt::white);

    int y = 25;
    painter->drawText(10, y, QString("Nodes: %1").arg(resultData_.nodeCount()));
    painter->drawText(10, y + 18, QString("Elements: %1").arg(resultData_.elementCount()));
    painter->drawText(10, y + 36, QString("Displacements: %1").arg(resultData_.displacementCount()));
    painter->drawText(10, y + 54, QString("Stress: %1").arg(resultData_.stressCount()));

    if (resultData_.hasStress()) {
        painter->drawText(10, y + 72,
            QString("VM: %1 … %2 MPa")
            .arg(resultData_.stressMinVonMises(), 0, 'g', 4)
            .arg(resultData_.stressMaxVonMises(), 0, 'g', 4));
    }
    if (resultData_.hasDisplacements()) {
        painter->drawText(10, y + 90,
            QString("Max disp: %1 mm").arg(resultData_.displacementMaxMagnitude(), 0, 'g', 4));
    }

    QString modeStr;
    switch (mode_) {
        case Mode::Geometry: modeStr = "Geometry"; break;
        case Mode::Mesh: modeStr = "Mesh"; break;
        case Mode::Surface: modeStr = "Surface"; break;
        case Mode::VonMises: modeStr = "Von Mises Stress"; break;
        case Mode::DisplacementMagnitude: modeStr = "Displacement Magnitude"; break;
        case Mode::Deformed: modeStr = "Deformed Shape"; break;
        case Mode::MeshWithStress: modeStr = "Mesh + Stress"; break;
        case Mode::Sxx: modeStr = "Sxx"; break;
        case Mode::Syy: modeStr = "Syy"; break;
        case Mode::Szz: modeStr = "Szz"; break;
        case Mode::Sxy: modeStr = "Sxy"; break;
        case Mode::Syz: modeStr = "Syz"; break;
        case Mode::Sxz: modeStr = "Sxz"; break;
        default: modeStr = "Unknown";
    }
    painter->drawText(10, y + 110, QString("Mode: %1").arg(modeStr));
}

// ---------------------------------------------------------------------------
// OpenGL lifecycle
// ---------------------------------------------------------------------------

void FeaViewport::initializeGL() {
    initializeOpenGLFunctions();

    if (!vao_.create() || !vbo_.create() || !ebo_.create()) {
        glError_ = QStringLiteral("Could not create OpenGL mesh buffers.");
        qWarning() << glError_;
        return;
    }

    glClearColor(0.07f, 0.09f, 0.12f, 1.0f);
    glEnable(GL_DEPTH_TEST);

    const char* vertexSrc = R"(
        #version 330 core
        layout(location = 0) in vec3 a_position;
        layout(location = 1) in vec3 a_normal;
        layout(location = 2) in vec3 a_color;
        uniform mat4 u_modelView;
        uniform mat4 u_projection;
        out vec3 v_color;
        out vec3 v_normal;
        out vec3 v_posView;
        void main() {
            vec4 pos = u_modelView * vec4(a_position, 1.0);
            gl_Position = u_projection * pos;
            v_color = a_color;
            v_normal = mat3(u_modelView) * a_normal;
            v_posView = pos.xyz;
        }
    )";

    const char* fragmentSrc = R"(
        #version 330 core
        in vec3 v_color;
        in vec3 v_normal;
        in vec3 v_posView;
        out vec4 fragColor;
        uniform vec3 u_lightPos;
        void main() {
            vec3 N = normalize(v_normal);
            vec3 L = normalize(u_lightPos - v_posView);
            float diff = max(dot(N, L), 0.2);
            vec3 col = v_color * diff;
            fragColor = vec4(col, 1.0);
        }
    )";

    program_ = new QOpenGLShaderProgram();
    if (!program_->addShaderFromSourceCode(QOpenGLShader::Vertex, vertexSrc) ||
        !program_->addShaderFromSourceCode(QOpenGLShader::Fragment, fragmentSrc)) {
        glError_ = program_->log();
        qWarning() << "3D mesh viewer shader compilation failed:" << glError_;
        return;
    }
    program_->bindAttributeLocation("a_position", 0);
    program_->bindAttributeLocation("a_normal", 1);
    program_->bindAttributeLocation("a_color", 2);
    if (!program_->link()) {
        glError_ = program_->log();
        qWarning() << "3D mesh viewer shader link failed:" << glError_;
        return;
    }

    // Upload vertex data to GPU now that an OpenGL context is available.
    // applyResultData() may have been called before initializeGL() (e.g.
    // synchronous .inp loading in the dialog constructor), so the buffers
    // need to be (re)built here to avoid rendering an empty/blank view.
    if (hasResults_) {
        rebuildBuffers();
    }
}

void FeaViewport::resizeGL(int w, int h) {
    glViewport(0, 0, w, h);
    projection_.setToIdentity();
    projection_.perspective(45.0, static_cast<double>(w) / std::max(h, 1), 0.01, 1000.0);
}

void FeaViewport::paintGL() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (!glError_.isEmpty() || !hasResults_ || vertices_.empty()) {
        QPainter painter(this);
        painter.setPen(Qt::white);
        painter.drawText(rect(), Qt::AlignCenter,
                         !glError_.isEmpty()
                             ? glError_
                             : (!hasResults_
                                    ? QStringLiteral("No mesh data loaded.")
                                    : QStringLiteral("No supported 3D elements found.")));
        return;
    }

    program_->bind();
    program_->setUniformValue("u_projection", projection_);

    view_.setToIdentity();
    view_.lookAt(cameraPosition_, cameraTarget_, cameraUp_);
    program_->setUniformValue("u_modelView", view_);

    QVector3D lightPos = cameraPosition_ + QVector3D(50.0, 50.0, 50.0);
    program_->setUniformValue("u_lightPos", lightPos);

    vao_.bind();

    if (wireframe_) glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices_.size()),
                   GL_UNSIGNED_INT, nullptr);
    if (wireframe_) glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    if (showEdges_ && !edgeIndices_.empty()) {
        glLineWidth(0.5f);
        glDrawElements(GL_LINES, static_cast<GLsizei>(edgeIndices_.size()),
                       GL_UNSIGNED_INT,
                       reinterpret_cast<const void*>(indices_.size() * sizeof(unsigned int)));
    }

    vao_.release();
    program_->release();
}

// ---------------------------------------------------------------------------
// Input handling
// ---------------------------------------------------------------------------

void FeaViewport::mousePressEvent(QMouseEvent* event) {
    lastMousePos_ = event->pos();
    if (event->button() == Qt::LeftButton) leftButtonDown_ = true;
    if (event->button() == Qt::RightButton) rightButtonDown_ = true;
    event->accept();
}

void FeaViewport::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) leftButtonDown_ = false;
    if (event->button() == Qt::RightButton) rightButtonDown_ = false;
    event->accept();
}

void FeaViewport::mouseMoveEvent(QMouseEvent* event) {
    QPoint delta = event->pos() - lastMousePos_;
    lastMousePos_ = event->pos();

    if (leftButtonDown_) {
        double angleX = delta.y() * 0.5;
        double angleY = delta.x() * 0.5;
        QQuaternion rotX = QQuaternion::fromAxisAndAngle(QVector3D(1, 0, 0), angleX);
        QQuaternion rotY = QQuaternion::fromAxisAndAngle(QVector3D(0, 1, 0), angleY);
        rotation_ = rotY * rotation_ * rotX;
        cameraPosition_ = cameraTarget_ + rotation_ * QVector3D(0, 0, cameraDistance_);
        update();
    } else if (rightButtonDown_) {
        QVector3D viewDir = (cameraPosition_ - cameraTarget_).normalized();
        QVector3D right = QVector3D::crossProduct(cameraUp_, viewDir).normalized();
        QVector3D up = cameraUp_.normalized();
        double panScale = cameraDistance_ * 0.001;
        cameraTarget_ += right * (-delta.x() * panScale) + up * (delta.y() * panScale);
        cameraPosition_ = cameraTarget_ + rotation_ * QVector3D(0, 0, cameraDistance_);
        update();
    }
    event->accept();
}

void FeaViewport::wheelEvent(QWheelEvent* event) {
    double zoomFactor = event->angleDelta().y() > 0 ? 0.9 : 1.1;
    cameraDistance_ *= zoomFactor;
    cameraDistance_ = std::clamp(cameraDistance_, bboxDiagonal_ * 0.1, bboxDiagonal_ * 50.0);
    cameraPosition_ = cameraTarget_ + rotation_ * QVector3D(0, 0, cameraDistance_);
    update();
    event->accept();
}

void FeaViewport::keyPressEvent(QKeyEvent* event) {
    switch (event->key()) {
        case Qt::Key_1: setMode(Mode::Geometry); break;
        case Qt::Key_2: setMode(Mode::Mesh); break;
        case Qt::Key_3: setMode(Mode::Surface); break;
        case Qt::Key_4: setMode(Mode::VonMises); break;
        case Qt::Key_5: setMode(Mode::DisplacementMagnitude); break;
        case Qt::Key_6: setMode(Mode::Deformed); break;
        case Qt::Key_7: setMode(Mode::MeshWithStress); break;
        case Qt::Key_8: setMode(Mode::Sxx); break;
        case Qt::Key_9: setMode(Mode::Syy); break;
        case Qt::Key_0: setMode(Mode::Szz); break;
        case Qt::Key_R: resetCamera(); break;
        case Qt::Key_I: setIsometric(); break;
        case Qt::Key_T: setTopView(); break;
        case Qt::Key_F: setFrontView(); break;
        case Qt::Key_S: setSideView(); break;
        case Qt::Key_E: setShowEdges(!showEdges_); break;
        case Qt::Key_W: setWireframe(!wireframe_); break;
        default: QOpenGLWidget::keyPressEvent(event);
    }
    event->accept();
}

// ---------------------------------------------------------------------------
// MeshViewerDialog
// ---------------------------------------------------------------------------

MeshViewerDialog::MeshViewerDialog(const QString& frdOrInpPath, QWidget* parent)
    : QDialog(parent) {
    setWindowTitle(QStringLiteral("3D FEA Results Viewer"));
    resize(1100, 750);

    auto* layout = new QVBoxLayout(this);

    viewport_ = new FeaViewport(this);
    layout->addWidget(viewport_, 1);

    auto* ctrl = new QHBoxLayout;

    auto* modeLabel = new QLabel(QStringLiteral("Mode:"), this);
    ctrl->addWidget(modeLabel);

    auto* modeCombo = new QComboBox(this);
    modeCombo->addItem(QStringLiteral("Geometry"), static_cast<int>(FeaViewport::Mode::Geometry));
    modeCombo->addItem(QStringLiteral("Mesh"), static_cast<int>(FeaViewport::Mode::Mesh));
    modeCombo->addItem(QStringLiteral("Surface"), static_cast<int>(FeaViewport::Mode::Surface));
    modeCombo->addItem(QStringLiteral("Von Mises Stress"), static_cast<int>(FeaViewport::Mode::VonMises));
    modeCombo->addItem(QStringLiteral("Displacement"), static_cast<int>(FeaViewport::Mode::DisplacementMagnitude));
    modeCombo->addItem(QStringLiteral("Deformed"), static_cast<int>(FeaViewport::Mode::Deformed));
    modeCombo->addItem(QStringLiteral("Mesh + Stress"), static_cast<int>(FeaViewport::Mode::MeshWithStress));
    modeCombo->addItem(QStringLiteral("Sxx"), static_cast<int>(FeaViewport::Mode::Sxx));
    modeCombo->addItem(QStringLiteral("Syy"), static_cast<int>(FeaViewport::Mode::Syy));
    modeCombo->addItem(QStringLiteral("Szz"), static_cast<int>(FeaViewport::Mode::Szz));
    modeCombo->addItem(QStringLiteral("Sxy"), static_cast<int>(FeaViewport::Mode::Sxy));
    modeCombo->addItem(QStringLiteral("Syz"), static_cast<int>(FeaViewport::Mode::Syz));
    modeCombo->addItem(QStringLiteral("Sxz"), static_cast<int>(FeaViewport::Mode::Sxz));
    connect(modeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this, modeCombo](int idx) {
                viewport_->setMode(static_cast<FeaViewport::Mode>(modeCombo->itemData(idx).toInt()));
            });
    ctrl->addWidget(modeCombo);

    auto* edgeCheck = new QCheckBox(QStringLiteral("Edges"), this);
    edgeCheck->setChecked(true);
    connect(edgeCheck, &QCheckBox::toggled, viewport_, &FeaViewport::setShowEdges);
    ctrl->addWidget(edgeCheck);

    auto* wireCheck = new QCheckBox(QStringLiteral("Wireframe"), this);
    connect(wireCheck, &QCheckBox::toggled, viewport_, &FeaViewport::setWireframe);
    ctrl->addWidget(wireCheck);

    ctrl->addStretch();

    auto* isoBtn = new QPushButton(QStringLiteral("Isometric"), this);
    connect(isoBtn, &QPushButton::clicked, viewport_, &FeaViewport::setIsometric);
    ctrl->addWidget(isoBtn);

    auto* fitBtn = new QPushButton(QStringLiteral("Fit"), this);
    connect(fitBtn, &QPushButton::clicked, viewport_, &FeaViewport::fitModel);
    ctrl->addWidget(fitBtn);

    auto* resetBtn = new QPushButton(QStringLiteral("Reset"), this);
    connect(resetBtn, &QPushButton::clicked, viewport_, &FeaViewport::resetCamera);
    ctrl->addWidget(resetBtn);

    ctrl->addStretch();

    auto* closeBtn = new QPushButton(QStringLiteral("Close"), this);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    ctrl->addWidget(closeBtn);

    layout->addLayout(ctrl);

    // Async FRD loading: parse on background thread, upload to OpenGL on GUI thread
    if (frdOrInpPath.endsWith(".frd", Qt::CaseInsensitive)) {
        using FrdResult = hsa::Result<hsa::FEAResultData>;
        auto* watcher = new QFutureWatcher<FrdResult>(this);
        connect(watcher, &QFutureWatcher<FrdResult>::finished,
                this, [this, watcher, frdOrInpPath]() {
                    auto result = watcher->result();
                    watcher->deleteLater();
                    if (result) {
                        viewport_->setResultData(std::move(result.value()));
                    } else {
                        QMessageBox::warning(this, QStringLiteral("Load Error"),
                                             QString::fromStdString(result.error().message));
                    }
                });
        watcher->setFuture(QtConcurrent::run([frdOrInpPath]() {
            FEAExecutionService svc;
            return svc.parseFrdFull(frdOrInpPath.toStdString());
        }));
    } else {
        QString error;
        if (!viewport_->loadInp(frdOrInpPath, &error)) {
            QMessageBox::warning(this, QStringLiteral("Load Error"), error);
        }
    }
}

MeshViewerDialog::~MeshViewerDialog() = default;

} // namespace hsa::gui