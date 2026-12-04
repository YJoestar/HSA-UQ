#pragma once

#include <QMainWindow>
#include <QVector>

class QPushButton;
class QStackedWidget;
class QWidget;
class QLineEdit;
class QListWidget;

namespace hsa::gui {

class PageWidget;
class ProjectModel;

class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private:
    void buildUi();
    void buildMenus();
    void createPages();
    void addPage(PageWidget* page, const QString& title);
    [[nodiscard]] QWidget* createSidebar();
    void navigateTo(int index);
    void refreshAll();
    void refreshCurrent();
    void openProjectDialog();
    void saveProjectDialog();
    void showAbout();
    void toggleTheme();
    void showCommandPalette();
    QWidget* createTopToolbar();
    void toggleSidebar();

    ProjectModel* model_{nullptr};
    QStackedWidget* stack_{nullptr};
    QWidget* content_{nullptr};
    QVector<PageWidget*> pages_;
    QVector<QPushButton*> navButtons_;
    QWidget* sidebar_{nullptr};
    QWidget* topToolbar_{nullptr};
    bool sidebarCollapsed_{false};
};

} // namespace hsa::gui
