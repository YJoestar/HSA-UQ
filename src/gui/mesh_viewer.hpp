#pragma once

#include <QDialog>
#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLBuffer>
#include <QOpenGLVertexArrayObject>
#include <QMatrix4x4>
#include <QQuaternion>
#include <QVector3D>
#include <QVector2D>

#include "hsa/fea.hpp"
#include "hsa/fea_execution_service.hpp"

#include <unordered_map>
#include <vector>
#include <string>

namespace hsa::gui {

struct Vertex {
    QVector3D position;
    QVector3D normal;
    QVector3D color;
    float displacementScale{0.0f};
    int nodeId{-1};
};

struct Triangle {
    int v[3];
};

struct ElementFace {
    int elementId;
    int cornerNodes[4];  // face corner node IDs
    int midsideNodes[4]; // face midside node IDs (for quadratic)
};

class FeaViewport final : public QOpenGLWidget, protected QOpenGLFunctions {
    Q_OBJECT
public:
    explicit FeaViewport(QWidget* parent = nullptr);
    ~FeaViewport() override;

    bool loadFrd(const QString& frdPath, QString* error = nullptr);
    bool loadInp(const QString& inpPath, QString* error = nullptr);

    // Set already-parsed result data (called on GUI thread after background parse)
    void setResultData(FEAResultData data);

private:
    void applyResultData(FEAResultData data);

public:
    // Display modes
    enum class Mode {
        Geometry,
        Mesh,
        Surface,
        VonMises,
        DisplacementMagnitude,
        DisplacementComponents,
        Sxx,
        Syy,
        Szz,
        Sxy,
        Syz,
        Sxz,
        Deformed,
        MeshWithStress,
    };
    Q_ENUM(Mode)

    void setMode(Mode m);
    Mode mode() const { return mode_; }

    void setDeformationScale(double s);
    double deformationScale() const { return deformationScale_; }

    void setShowEdges(bool e);
    bool showEdges() const { return showEdges_; }

    void setWireframe(bool w);
    bool wireframe() const { return wireframe_; }

    void resetCamera();
    void fitModel();

    // Camera presets
    void setIsometric();
    void setTopView();
    void setFrontView();
    void setSideView();

    // Data access
    const FEAResultData& resultData() const { return resultData_; }
    bool hasResults() const { return hasResults_; }

signals:
    void modeChanged(int);
    void resultsLoaded(bool);

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;

    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    void buildSurfaceTriangles();
    void buildElementEdges();
    void rebuildBuffers();
    void updateScalarColors();
    QVector3D stressToColor(double vonMises, double vmin, double vmax) const;
    void drawScalarBar(QPainter* painter);
    void drawInfoOverlay(QPainter* painter);

    QOpenGLShaderProgram* program_{nullptr};
    QOpenGLVertexArrayObject vao_;
    QOpenGLBuffer vbo_{QOpenGLBuffer::VertexBuffer};
    QOpenGLBuffer ebo_{QOpenGLBuffer::IndexBuffer};
    QString glError_;

    QMatrix4x4 projection_;
    QMatrix4x4 view_;
    QQuaternion rotation_;
    QVector3D cameraPosition_;
    QVector3D cameraTarget_;
    QVector3D cameraUp_;
    double cameraDistance_{1.0};
    double cameraZoom_{1.0};

    QPoint lastMousePos_;
    bool leftButtonDown_{false};
    bool rightButtonDown_{false};

    Mode mode_{Mode::Geometry};
    double deformationScale_{1.0};
    bool showEdges_{true};
    bool wireframe_{false};

    FEAResultData resultData_;
    bool hasResults_{false};

    // GPU buffers
    std::vector<Vertex> vertices_;
    std::vector<unsigned int> indices_;
    std::vector<unsigned int> edgeIndices_;
    std::unordered_map<int, int> nodeToVertex_;

    // Bounding box
    QVector3D bboxMin_;
    QVector3D bboxMax_;
    QVector3D bboxCenter_;
    double bboxDiagonal_{1.0};

    // Scalar range
    double scalarMin_{0.0};
    double scalarMax_{1.0};
    QString scalarLabel_;
    QString scalarUnits_;
};

class MeshViewerDialog final : public QDialog {
    Q_OBJECT
public:
    explicit MeshViewerDialog(const QString& frdOrInpPath, QWidget* parent = nullptr);
    ~MeshViewerDialog() override;

private:
    FeaViewport* viewport_{nullptr};
};

} // namespace hsa::gui
