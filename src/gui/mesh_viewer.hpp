#pragma once

#include <QDialog>

namespace hsa::gui {

class MeshViewerDialog final : public QDialog {
public:
    explicit MeshViewerDialog(const QString& inputDeck, QWidget* parent = nullptr);
};

} // namespace hsa::gui
