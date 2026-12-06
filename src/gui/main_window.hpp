#pragma once

#include "gui/theme/ThemeTokens.hpp"

#include <QMainWindow>
#include <QVariantAnimation>
#include <QVector>

class QAction;
class QLabel;
class QLineEdit;
class QPushButton;
class QScrollArea;
class QStackedWidget;
class QWidget;

namespace hsa::gui {

class PageWidget;
class ProjectModel;

class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

    // Public navigation and QA hooks used by the non-interactive capture mode.
    void showPage(int index);
    void captureUi(const QString& directory);
    void dumpUi(const QString& path);

    // Test seam: expose the project model for GUI-level testing.
    [[nodiscard]] ProjectModel* model() const { return model_; }

    // Test seam: expose the page stack for GUI-level testing.
    [[nodiscard]] QStackedWidget* stack() const { return stack_; }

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
    void runClassroomDemo();
    void resetClassroomDemo();
    void openClassroomReport();
    QWidget* createTopToolbar();
    void toggleSidebar();
    void onThemeChanged(ThemeMode mode);
    void rebuildNavIcons();
    void updateThemeChrome();
    void applySidebarCollapsed();

    [[nodiscard]] bool reducedMotion() const { return reducedMotion_; }
    void setReducedMotion(bool enabled);

    ProjectModel* model_{nullptr};
    QStackedWidget* stack_{nullptr};
    QWidget* content_{nullptr};
    QVector<PageWidget*> pages_;
    QVector<QScrollArea*> pageScrolls_;
    QVector<QPushButton*> navButtons_;
    QVector<QLabel*> navGroupLabels_;
    QWidget* sidebar_{nullptr};
    QWidget* topToolbar_{nullptr};
    QWidget* brandText_{nullptr};
    QLabel* sidebarLogo_{nullptr};
    QLabel* versionLabel_{nullptr};
    QLabel* breadcrumb_{nullptr};
    QLabel* themeStatus_{nullptr};
    QPushButton* themeButton_{nullptr};
    QAction* themeAction_{nullptr};
    QVariantAnimation* sidebarWidthAnimation_{nullptr};
    QMap<QPushButton*, QVariantAnimation*> navHoverAnimations_;
    QMap<QPushButton*, qreal> navHoverLevels_;
    bool sidebarCollapsed_{false};
    bool reducedMotion_{false};

    void animateSidebarWidth(int targetWidth);
    void onSidebarWidthChanged(const QVariant& value);
    bool eventFilter(QObject* obj, QEvent* event) override;
    void animateNavButtonHover(QPushButton* button, qreal targetLevel);
};

} // namespace hsa::gui
