#include "gui/main_window.hpp"

#include "gui/pages.hpp"
#include "gui/project_model.hpp"
#include "gui/theme.hpp"
#include "gui/widgets.hpp"
#include "hsa/version.hpp"

#include <QAction>
#include <QButtonGroup>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QApplication>
#include <QDialog>
#include <QLineEdit>
#include <QListWidget>
#include <QShortcut>
#include <QSettings>
#include <QCoreApplication>

#include <array>

namespace hsa::gui {
namespace {

struct PageDefinition {
    const char* title;
    const char* group;
};

constexpr std::array<PageDefinition, 11> kPageDefinitions{{
    {"Overview", "WORKSPACE"},
    {"New Assessment", "WORKSPACE"},
    {"Import Dataset", "WORKSPACE"},
    {"Assessment Configuration", "WORKSPACE"},
    {"Run Assessment", "WORKSPACE"},
    {"Results", "RESULTS"},
    {"Sensitivity Analysis", "RESULTS"},
    {"Mesh Study", "RESULTS"},
    {"Benchmark Centre", "EVIDENCE"},
    {"Project History", "EVIDENCE"},
    {"Settings / About", "APPLICATION"},
}};

} // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    model_ = new ProjectModel(this);
    buildUi();
    buildMenus();

    connect(model_, &ProjectModel::statusMessage, this,
            [this](const QString& message) { statusBar()->showMessage(message, 9000); });
    connect(model_, &ProjectModel::errorOccurred, this,
            [this](const QString& title, const QString& message) {
                statusBar()->showMessage(title + QStringLiteral(": ") + message, 12000);
            });
    connect(model_, &ProjectModel::projectReset, this, [this] { refreshAll(); });
    connect(model_, &ProjectModel::datasetChanged, this, [this] { refreshAll(); });
    connect(model_, &ProjectModel::configurationChanged, this, [this] { refreshCurrent(); });
    connect(model_, &ProjectModel::runCompleted, this, [this] { refreshAll(); });
    connect(model_, &ProjectModel::reportGenerated, this, [this] { refreshAll(); });
    connect(model_, &ProjectModel::historyChanged, this, [this] { refreshAll(); });

    navigateTo(static_cast<int>(PageIndex::Overview));
    statusBar()->showMessage(
        QStringLiteral("HSA-UQ %1 ready. Load the synthetic demonstration or open a project.")
            .arg(QString::fromLatin1(kApplicationVersion)));
}

MainWindow::~MainWindow() = default;

void MainWindow::buildUi() {
    setWindowTitle(
        QStringLiteral("HSA-UQ — Hot-Spot Analysis with Uncertainty Quantification"));
    setWindowIcon(QIcon(QStringLiteral(":/resources/branding/app-icon.svg")));
    resize(1460, 940);
    setMinimumSize(1120, 720);

    content_ = new QWidget(this);
    content_->setObjectName(QStringLiteral("contentArea"));
    auto* rootLayout = new QVBoxLayout(content_);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    topToolbar_ = createTopToolbar();
    rootLayout->addWidget(topToolbar_);

    auto* workspace = new QWidget(content_);
    auto* layout = new QHBoxLayout(workspace);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    stack_ = new QStackedWidget(content_);
    stack_->setObjectName(QStringLiteral("contentArea"));
    createPages();

    sidebar_ = createSidebar();
    layout->addWidget(sidebar_);
    layout->addWidget(stack_, 1);
    rootLayout->addWidget(workspace, 1);
    setCentralWidget(content_);

    statusBar()->setSizeGripEnabled(true);
    auto* commandShortcut = new QShortcut(
        QKeySequence(QStringLiteral("Ctrl+K")), this);
    connect(commandShortcut, &QShortcut::activated, this,
            &MainWindow::showCommandPalette);
}

void MainWindow::createPages() {
    auto* overview = new OverviewPage(model_);
    auto* newAssessment = new NewAssessmentPage(model_);
    auto* import = new ImportDatasetPage(model_);
    auto* configuration = new ConfigurationPage(model_);
    auto* run = new RunAssessmentPage(model_);
    auto* results = new ResultsPage(model_);
    auto* sensitivity = new SensitivityPage(model_);
    auto* mesh = new MeshStudyPage(model_);
    auto* benchmark = new BenchmarkPage(model_);
    auto* history = new HistoryPage(model_);
    auto* settings = new SettingsPage(model_);

    addPage(overview, QStringLiteral("Overview"));
    addPage(newAssessment, QStringLiteral("New Assessment"));
    addPage(import, QStringLiteral("Import Dataset"));
    addPage(configuration, QStringLiteral("Assessment Configuration"));
    addPage(run, QStringLiteral("Run Assessment"));
    addPage(results, QStringLiteral("Results"));
    addPage(sensitivity, QStringLiteral("Sensitivity Analysis"));
    addPage(mesh, QStringLiteral("Mesh Study"));
    addPage(benchmark, QStringLiteral("Benchmark Centre"));
    addPage(history, QStringLiteral("Project History"));
    addPage(settings, QStringLiteral("Settings / About"));

    for (auto* page : pages_) {
        connect(page, &PageWidget::navigateRequested, this,
                [this](int index) { navigateTo(index); });
    }
}

void MainWindow::addPage(PageWidget* page, const QString& title) {
    auto* scroll = new QScrollArea(stack_);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidget(page);
    scroll->setAccessibleName(title);
    stack_->addWidget(scroll);
    pages_.push_back(page);
}

QWidget* MainWindow::createSidebar() {
    auto* sidebar = new QFrame(this);
    sidebar->setObjectName(QStringLiteral("sidebar"));
    sidebar->setFixedWidth(252);
    auto* layout = new QVBoxLayout(sidebar);
    layout->setContentsMargins(0, 20, 0, 14);
    layout->setSpacing(2);

    auto* brandRow = new QHBoxLayout;
    brandRow->setContentsMargins(16, 0, 16, 0);
    brandRow->setSpacing(10);
    auto* logo = new QLabel(sidebar);
    const QIcon icon(QStringLiteral(":/resources/branding/symbol.svg"));
    if (!icon.isNull()) {
        logo->setPixmap(icon.pixmap(36, 36));
    }
    brandRow->addWidget(logo);
    auto* brandColumn = new QVBoxLayout;
    brandColumn->setSpacing(0);
    auto* brand = new QLabel(QStringLiteral("HSA-UQ"), sidebar);
    brand->setObjectName(QStringLiteral("sidebarBrand"));
    auto* subtitle = new QLabel(QStringLiteral("Hot-Spot Analysis\nUncertainty Quantification"),
                                sidebar);
    subtitle->setObjectName(QStringLiteral("sidebarSubtitle"));
    brandColumn->addWidget(brand);
    brandColumn->addWidget(subtitle);
    brandRow->addLayout(brandColumn, 1);
    layout->addLayout(brandRow);
    layout->addSpacing(16);

    auto* group = new QButtonGroup(sidebar);
    group->setExclusive(true);
    auto* navLayout = new QVBoxLayout;
    navLayout->setContentsMargins(0, 0, 0, 0);
    navLayout->setSpacing(1);
    QString currentGroup;
    for (int index = 0; index < static_cast<int>(kPageDefinitions.size()); ++index) {
        const auto& definition = kPageDefinitions[static_cast<std::size_t>(index)];
        const QString groupName = QString::fromLatin1(definition.group);
        if (groupName != currentGroup) {
            currentGroup = groupName;
            auto* label = new QLabel(
                QCoreApplication::translate("MainWindow", definition.group), sidebar);
            label->setStyleSheet(QStringLiteral(
                "color:#7f96ad; font-size:8pt; font-weight:700; letter-spacing:1px;"
                "padding:12px 16px 4px 18px;"));
            navLayout->addWidget(label);
        }
        auto* button = new QPushButton(
            QCoreApplication::translate("MainWindow", definition.title), sidebar);
        button->setObjectName(QStringLiteral("navButton"));
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
        group->addButton(button, index);
        navLayout->addWidget(button);
        navButtons_.push_back(button);
        connect(button, &QPushButton::clicked, this, [this, index] { navigateTo(index); });
    }
    layout->addLayout(navLayout);
    layout->addStretch();

    auto* version = new QLabel(
        QStringLiteral("Version %1  |  C++20 + Qt 6\nIIW type a welded plate")
            .arg(QString::fromLatin1(kApplicationVersion)),
        sidebar);
    version->setObjectName(QStringLiteral("sidebarVersion"));
    version->setContentsMargins(18, 8, 12, 0);
    layout->addWidget(version);
    return sidebar;
}

QWidget* MainWindow::createTopToolbar() {
    auto* toolbar = new QFrame(this);
    toolbar->setObjectName(QStringLiteral("topToolbar"));
    toolbar->setFixedHeight(52);
    auto* layout = new QHBoxLayout(toolbar);
    layout->setContentsMargins(12, 6, 12, 6);
    layout->setSpacing(8);

    auto* collapse = new QPushButton(QStringLiteral("☰"), toolbar);
    collapse->setToolTip(QStringLiteral("Collapse navigation"));
    collapse->setFixedWidth(38);
    collapse->setAccessibleName(QStringLiteral("Collapse navigation"));
    layout->addWidget(collapse);
    connect(collapse, &QPushButton::clicked, this, &MainWindow::toggleSidebar);

    auto* breadcrumb = new QLabel(QStringLiteral("WORKSPACE  /  Overview"), toolbar);
    breadcrumb->setObjectName(QStringLiteral("toolbarBreadcrumb"));
    layout->addWidget(breadcrumb, 1);

    auto* search = new QPushButton(QStringLiteral("Search or command  Ctrl+K"), toolbar);
    search->setObjectName(QStringLiteral("toolbarSearch"));
    search->setMinimumWidth(220);
    search->setCursor(Qt::PointingHandCursor);
    layout->addWidget(search);
    connect(search, &QPushButton::clicked, this, &MainWindow::showCommandPalette);

    auto* theme = new QPushButton(
        currentTheme() == ThemeMode::Dark ? QStringLiteral("Light") : QStringLiteral("Dark"),
        toolbar);
    theme->setObjectName(QStringLiteral("toolbarTheme"));
    theme->setAccessibleName(QStringLiteral("Toggle application theme"));
    layout->addWidget(theme);
    connect(theme, &QPushButton::clicked, this, [this, theme] {
        toggleTheme();
        theme->setText(currentTheme() == ThemeMode::Dark
                           ? QStringLiteral("Light")
                           : QStringLiteral("Dark"));
    });

    return toolbar;
}

void MainWindow::toggleSidebar() {
    sidebarCollapsed_ = !sidebarCollapsed_;
    if (sidebar_) sidebar_->setFixedWidth(sidebarCollapsed_ ? 72 : 252);
    if (sidebarCollapsed_) {
        for (auto* button : navButtons_) button->setText(QString());
    } else {
        for (int index = 0; index < navButtons_.size(); ++index) {
            navButtons_[index]->setText(
                QCoreApplication::translate("MainWindow", kPageDefinitions[index].title));
        }
    }
}

void MainWindow::toggleTheme() {
    const ThemeMode next = currentTheme() == ThemeMode::Light
                               ? ThemeMode::Dark
                               : ThemeMode::Light;
    setTheme(next);
    qApp->setStyleSheet(hsa::gui::styleSheet(next));
    for (auto* page : pages_) page->refresh();
}

void MainWindow::showCommandPalette() {
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("HSA-UQ Commands"));
    dialog.resize(620, 420);
    auto* layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(8);
    auto* search = new QLineEdit(&dialog);
    search->setPlaceholderText(QStringLiteral("Find a page or command"));
    search->setClearButtonEnabled(true);
    layout->addWidget(search);
    auto* list = new QListWidget(&dialog);
    list->setObjectName(QStringLiteral("commandPalette"));
    layout->addWidget(list, 1);

    struct Entry {
        QString title;
        QString kind;
        int page;
    };
    QVector<Entry> entries;
    for (int index = 0; index < static_cast<int>(kPageDefinitions.size()); ++index) {
        entries.push_back({QCoreApplication::translate("MainWindow",
                                                        kPageDefinitions[index].title),
                           QStringLiteral("Page"), index});
    }
    entries.push_back({QStringLiteral("Toggle light/dark theme"),
                       QStringLiteral("Command"), -1});
    entries.push_back({QStringLiteral("Open project"),
                       QStringLiteral("Command"), -2});
    entries.push_back({QStringLiteral("Save project"),
                       QStringLiteral("Command"), -3});
    entries.push_back({QStringLiteral("About HSA-UQ"),
                       QStringLiteral("Command"), -4});

    auto refreshList = [&]() {
        list->clear();
        const QString query = search->text().trimmed().toLower();
        for (const auto& entry : entries) {
            if (!query.isEmpty() &&
                !entry.title.toLower().contains(query) &&
                !entry.kind.toLower().contains(query)) continue;
            auto* item = new QListWidgetItem(
                QStringLiteral("%1    %2").arg(entry.title, entry.kind), list);
            item->setData(Qt::UserRole, entry.page);
        }
        if (list->count() > 0) list->setCurrentRow(0);
    };
    refreshList();

    connect(search, &QLineEdit::textChanged, &dialog, [&](const QString&) { refreshList(); });
    connect(search, &QLineEdit::returnPressed, &dialog, [&] {
        if (list->currentItem()) list->setCurrentRow(list->currentRow());
        dialog.accept();
    });
    connect(list, &QListWidget::itemActivated, &dialog,
            [&](QListWidgetItem* item) {
                const int action = item->data(Qt::UserRole).toInt();
                if (action >= 0) navigateTo(action);
                else if (action == -1) toggleTheme();
                else if (action == -2) openProjectDialog();
                else if (action == -3) saveProjectDialog();
                else if (action == -4) showAbout();
                dialog.accept();
            });
    search->setFocus();
    dialog.exec();
}

void MainWindow::buildMenus() {
    auto* file = menuBar()->addMenu(QStringLiteral("&File"));
    auto* openAction = file->addAction(QStringLiteral("Open Project..."));
    openAction->setShortcut(QKeySequence::Open);
    connect(openAction, &QAction::triggered, this, [this] { openProjectDialog(); });
    auto* saveAction = file->addAction(QStringLiteral("Save Project As..."));
    saveAction->setShortcut(QKeySequence::Save);
    connect(saveAction, &QAction::triggered, this, [this] { saveProjectDialog(); });
    file->addSeparator();
    auto* exitAction = file->addAction(QStringLiteral("Exit"));
    exitAction->setShortcut(QKeySequence::Quit);
    connect(exitAction, &QAction::triggered, this, &QMainWindow::close);

    auto* assessment = menuBar()->addMenu(QStringLiteral("&Assessment"));
    auto* runAction = assessment->addAction(QStringLiteral("Go to Run Assessment"));
    runAction->setShortcut(Qt::Key_F5);
    connect(runAction, &QAction::triggered, this, [this] {
        navigateTo(static_cast<int>(PageIndex::RunAssessment));
    });
    auto* resultsAction = assessment->addAction(QStringLiteral("Go to Results"));
    connect(resultsAction, &QAction::triggered, this, [this] {
        navigateTo(static_cast<int>(PageIndex::Results));
    });

    auto* view = menuBar()->addMenu(QStringLiteral("&View"));
    for (int index = 0; index < static_cast<int>(kPageDefinitions.size()); ++index) {
        auto* action = view->addAction(
            QCoreApplication::translate(
                "MainWindow",
                kPageDefinitions[static_cast<std::size_t>(index)].title));
        connect(action, &QAction::triggered, this,
                [this, index] { navigateTo(index); });
    }

    auto* help = menuBar()->addMenu(QStringLiteral("&Help"));
    auto* verificationAction = help->addAction(QStringLiteral("Benchmark Centre"));
    connect(verificationAction, &QAction::triggered, this, [this] {
        navigateTo(static_cast<int>(PageIndex::Benchmark));
    });
    help->addSeparator();
    auto* aboutAction = help->addAction(QStringLiteral("About HSA-UQ"));
    connect(aboutAction, &QAction::triggered, this, [this] { showAbout(); });
}

void MainWindow::navigateTo(int index) {
    if (index < 0 || index >= pages_.size()) return;
    stack_->setCurrentIndex(index);
    if (index < navButtons_.size()) navButtons_.at(index)->setChecked(true);
    pages_.at(index)->refresh();
}

void MainWindow::refreshAll() {
    for (auto* page : pages_) page->refresh();
}

void MainWindow::refreshCurrent() {
    const int index = stack_->currentIndex();
    if (index >= 0 && index < pages_.size()) pages_.at(index)->refresh();
}

void MainWindow::openProjectDialog() {
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Open assessment project"), QDir::currentPath(),
        QStringLiteral("JSON configuration (*.json);;All files (*.*)"));
    if (path.isEmpty()) return;
    QString error;
    if (!model_->openProject(path, &error)) {
        QMessageBox::warning(this, QStringLiteral("Open project"), error);
        return;
    }
    statusBar()->showMessage(QStringLiteral("Project opened: %1").arg(path), 9000);
    navigateTo(static_cast<int>(PageIndex::Overview));
}

void MainWindow::saveProjectDialog() {
    QString suggestion = model_->configurationPath();
    if (suggestion.isEmpty()) {
        suggestion = QDir(model_->defaultReportDirectory())
                         .filePath(QStringLiteral("assessment.json"));
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Save assessment project"), suggestion,
        QStringLiteral("JSON configuration (*.json)"));
    if (path.isEmpty()) return;
    QString error;
    if (!model_->saveProject(path, &error)) {
        QMessageBox::warning(this, QStringLiteral("Save project"), error);
        return;
    }
    statusBar()->showMessage(QStringLiteral("Project saved: %1").arg(path), 9000);
}

void MainWindow::showAbout() {
    QMessageBox::about(
        this, QStringLiteral("About HSA-UQ"),
        QStringLiteral(
            "<h3>HSA-UQ %1</h3>"
            "<p>Hot-Spot Analysis with Uncertainty Quantification.</p>"
            "<p>IIW type-a welded-plate hot-spot fatigue assessment with exact linear "
            "(5/3, -2/3) and quadratic (63/25, -56/25, 18/25) extrapolation, a documented "
            "four-point rainflow count, IIW CA/VA S-N branches, thickness correction and "
            "Palmgren-Miner damage.</p>"
            "<p>Sensitivity analysis is deterministic. No experimental validation, general "
            "FEA solving, weld-root or effective notch stress assessment is claimed.</p>")
            .arg(QString::fromLatin1(kApplicationVersion)));
}

} // namespace hsa::gui
