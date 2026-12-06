#include "gui/main_window.hpp"

#include "gui/pages.hpp"
#include "gui/project_model.hpp"
#include "gui/theme.hpp"
#include "gui/theme/ThemeManager.hpp"
#include "gui/widgets.hpp"
#include "hsa/version.hpp"

#include <QAbstractItemView>
#include <QAction>
#include <QApplication>
#include <QButtonGroup>
#include <QComboBox>
#include <QCoreApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QDialog>
#include <QDir>
#include <QEvent>
#include <QEventLoop>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHash>
#include <QHBoxLayout>
#include <QIcon>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPixmap>
#include <QPoint>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QScreen>
#include <QShortcut>
#include <QSize>
#include <QStackedWidget>
#include <QStatusBar>
#include <QStyle>
#include <QTextStream>
#include <QThread>
#include <QUrl>
#include <QVBoxLayout>
#include <QSettings>

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>

namespace hsa::gui {
namespace {

struct PageDefinition {
    const char* title;
    const char* group;
};

constexpr std::array<PageDefinition, 13> kPageDefinitions{{
    {"Overview", "Workspace"},
    {"New Assessment", "Workspace"},
    {"Import Dataset", "Workspace"},
    {"Assessment Configuration", "Workspace"},
    {"Run Assessment", "Workspace"},
    {"Results", "Results"},
    {"Sensitivity Analysis", "Results"},
    {"Mesh Study", "Results"},
    {"Benchmark Centre", "Evidence"},
    {"Project History", "Evidence"},
    {"Settings / About", "Application"},
    {"FEA Integration", "Application"},
    {"Classroom Demo", "Demonstration"},
}};

constexpr double kPi = 3.14159265358979323846;

void settleUi() {
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QApplication::processEvents(QEventLoop::AllEvents, 60);
    QThread::msleep(60);
    QApplication::processEvents(QEventLoop::AllEvents, 60);
}

QPixmap navGlyph(int index, const QColor& color) {
    const qreal ratio = qApp != nullptr ? qApp->devicePixelRatio() : 1.0;
    const int side = 20;
    QPixmap pixmap(qRound(side * ratio), qRound(side * ratio));
    pixmap.setDevicePixelRatio(ratio);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    QPen pen(color, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    switch (index) {
    case 0: // Overview: four tiles
        painter.drawRoundedRect(QRectF(3.5, 3.5, 5.2, 5.2), 1.2, 1.2);
        painter.drawRoundedRect(QRectF(11.3, 3.5, 5.2, 5.2), 1.2, 1.2);
        painter.drawRoundedRect(QRectF(3.5, 11.3, 5.2, 5.2), 1.2, 1.2);
        painter.drawRoundedRect(QRectF(11.3, 11.3, 5.2, 5.2), 1.2, 1.2);
        break;
    case 1: // New assessment: document with plus
        painter.drawRoundedRect(QRectF(3.4, 3.0, 9.2, 14.0), 1.4, 1.4);
        painter.drawLine(QPointF(5.8, 7.0), QPointF(10.2, 7.0));
        painter.drawLine(QPointF(5.8, 9.8), QPointF(10.2, 9.8));
        painter.drawLine(QPointF(15.2, 11.6), QPointF(15.2, 16.8));
        painter.drawLine(QPointF(12.6, 14.2), QPointF(17.8, 14.2));
        break;
    case 2: // Import: tray with downward arrow
        painter.drawLine(QPointF(3.6, 11.4), QPointF(3.6, 16.2));
        painter.drawLine(QPointF(3.6, 16.2), QPointF(16.4, 16.2));
        painter.drawLine(QPointF(16.4, 11.4), QPointF(16.4, 16.2));
        painter.drawLine(QPointF(10.0, 3.2), QPointF(10.0, 11.2));
        painter.drawLine(QPointF(6.8, 8.0), QPointF(10.0, 11.2));
        painter.drawLine(QPointF(13.2, 8.0), QPointF(10.0, 11.2));
        break;
    case 3: // Configuration: sliders
        painter.drawLine(QPointF(3.0, 6.2), QPointF(17.0, 6.2));
        painter.drawLine(QPointF(3.0, 10.0), QPointF(17.0, 10.0));
        painter.drawLine(QPointF(3.0, 13.8), QPointF(17.0, 13.8));
        painter.setBrush(color);
        painter.drawEllipse(QPointF(7.0, 6.2), 1.9, 1.9);
        painter.drawEllipse(QPointF(13.0, 10.0), 1.9, 1.9);
        painter.drawEllipse(QPointF(8.4, 13.8), 1.9, 1.9);
        break;
    case 4: { // Run: play
        painter.drawEllipse(QRectF(3.0, 3.0, 14.0, 14.0));
        QPainterPath triangle;
        triangle.moveTo(8.2, 6.4);
        triangle.lineTo(14.2, 10.0);
        triangle.lineTo(8.2, 13.6);
        triangle.closeSubpath();
        painter.setBrush(color);
        painter.drawPath(triangle);
        break;
    }
    case 5: // Results: bars
        painter.drawLine(QPointF(3.4, 16.2), QPointF(16.6, 16.2));
        painter.drawLine(QPointF(6.0, 16.0), QPointF(6.0, 11.0));
        painter.drawLine(QPointF(10.0, 16.0), QPointF(10.0, 6.4));
        painter.drawLine(QPointF(14.0, 16.0), QPointF(14.0, 9.0));
        break;
    case 6: { // Sensitivity: response curve
        QPainterPath path;
        path.moveTo(3.0, 13.4);
        path.cubicTo(6.0, 13.4, 6.0, 5.2, 10.0, 9.0);
        path.cubicTo(13.0, 11.8, 14.2, 7.4, 17.0, 6.2);
        painter.drawPath(path);
        painter.setBrush(color);
        painter.drawEllipse(QPointF(10.0, 9.0), 1.5, 1.5);
        break;
    }
    case 7: // Mesh study: grid
        painter.drawRoundedRect(QRectF(3.4, 3.4, 13.2, 13.2), 1.2, 1.2);
        painter.drawLine(QPointF(8.2, 3.4), QPointF(8.2, 16.6));
        painter.drawLine(QPointF(11.8, 3.4), QPointF(11.8, 16.6));
        painter.drawLine(QPointF(3.4, 8.2), QPointF(16.6, 8.2));
        painter.drawLine(QPointF(3.4, 11.8), QPointF(16.6, 11.8));
        break;
    case 8: { // Benchmark: shield + check
        QPainterPath shield;
        shield.moveTo(10.0, 3.0);
        shield.lineTo(16.2, 5.2);
        shield.lineTo(16.2, 10.0);
        shield.cubicTo(16.2, 13.4, 13.0, 15.8, 10.0, 17.0);
        shield.cubicTo(7.0, 15.8, 3.8, 13.4, 3.8, 10.0);
        shield.lineTo(3.8, 5.2);
        shield.closeSubpath();
        painter.drawPath(shield);
        painter.drawLine(QPointF(6.8, 9.9), QPointF(9.2, 12.3));
        painter.drawLine(QPointF(9.2, 12.3), QPointF(13.2, 7.6));
        break;
    }
    case 9: // History: clock
        painter.drawEllipse(QRectF(3.0, 3.0, 14.0, 14.0));
        painter.drawLine(QPointF(10.0, 6.0), QPointF(10.0, 10.2));
        painter.drawLine(QPointF(10.0, 10.2), QPointF(13.0, 12.2));
        break;
    case 11: // FEA: structure element
        painter.drawRect(QRectF(3.0, 3.0, 14.0, 14.0));
        painter.drawLine(QPointF(3.0, 10.0), QPointF(17.0, 10.0));
        painter.drawLine(QPointF(10.0, 3.0), QPointF(10.0, 17.0));
        painter.drawLine(QPointF(3.0, 3.0), QPointF(10.0, 10.0));
        painter.drawLine(QPointF(10.0, 10.0), QPointF(17.0, 17.0));
        break;
    case 12: // Classroom demo: play triangle inside a frame
        painter.drawRoundedRect(QRectF(3.2, 3.2, 13.6, 13.6), 2.2, 2.2);
        {
            QPainterPath play;
            play.moveTo(QPointF(8.2, 6.6));
            play.lineTo(QPointF(14.2, 10.0));
            play.lineTo(QPointF(8.2, 13.4));
            play.closeSubpath();
            painter.drawPath(play);
        }
        break;
    default: { // Settings: gear
        painter.drawEllipse(QRectF(7.2, 7.2, 5.6, 5.6));
        for (int spoke = 0; spoke < 8; ++spoke) {
            const double angle = spoke * kPi / 4.0;
            painter.drawLine(QPointF(10.0 + 3.4 * std::cos(angle),
                                     10.0 + 3.4 * std::sin(angle)),
                             QPointF(10.0 + 5.5 * std::cos(angle),
                                     10.0 + 5.5 * std::sin(angle)));
        }
        break;
    }
    }
    return pixmap;
}

QIcon navIcon(int index, const Palette& palette) {
    QIcon icon;
    icon.addPixmap(navGlyph(index, palette.sidebarMuted), QIcon::Normal, QIcon::Off);
    icon.addPixmap(navGlyph(index, palette.sidebarText), QIcon::Active, QIcon::Off);
    icon.addPixmap(navGlyph(index, palette.sidebarActiveText), QIcon::Normal, QIcon::On);
    icon.addPixmap(navGlyph(index, palette.sidebarActiveText), QIcon::Active, QIcon::On);
    return icon;
}

QPixmap smallGlyph(const QColor& color, std::function<void(QPainter&)> draw) {
    const qreal ratio = qApp != nullptr ? qApp->devicePixelRatio() : 1.0;
    const int side = 16;
    QPixmap pixmap(qRound(side * ratio), qRound(side * ratio));
    pixmap.setDevicePixelRatio(ratio);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    QPen pen(color, 1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    draw(painter);
    return pixmap;
}

QIcon themeIcon(ThemeMode current, const Palette& palette) {
    if (current == ThemeMode::Light) {
        // Action switches to dark: show a moon.
        return QIcon(smallGlyph(palette.textSecondary, [](QPainter& painter) {
            QPainterPath moon;
            moon.addEllipse(QRectF(3.0, 1.8, 10.2, 10.2));
            QPainterPath cut;
            cut.addEllipse(QRectF(6.4, 0.8, 9.2, 9.2));
            painter.setBrush(painter.pen().color());
            painter.drawPath(moon.subtracted(cut));
        }));
    }
    // Action switches to light: show a sun.
    return QIcon(smallGlyph(palette.textSecondary, [](QPainter& painter) {
        painter.drawEllipse(QRectF(5.8, 5.8, 4.4, 4.4));
        for (int ray = 0; ray < 8; ++ray) {
            const double angle = ray * kPi / 4.0;
            painter.drawLine(QPointF(8.0 + 3.6 * std::cos(angle),
                                     8.0 + 3.6 * std::sin(angle)),
                             QPointF(8.0 + 5.3 * std::cos(angle),
                                     8.0 + 5.3 * std::sin(angle)));
        }
    }));
}

QIcon menuGlyph(const QColor& color) {
    return QIcon(smallGlyph(color, [](QPainter& painter) {
        painter.drawLine(QPointF(2.4, 4.4), QPointF(13.6, 4.4));
        painter.drawLine(QPointF(2.4, 8.0), QPointF(13.6, 8.0));
        painter.drawLine(QPointF(2.4, 11.6), QPointF(13.6, 11.6));
    }));
}

QString colorName(const QColor& color) {
    return color.name(QColor::HexRgb).toUpper();
}

void analyzeImage(const QString& path, QTextStream& out) {
    QImage source(path);
    if (source.isNull()) {
        out << "- " << QFileInfo(path).fileName() << ": missing\n";
        return;
    }
    const QImage image = source.convertToFormat(QImage::Format_RGB32);
    QHash<QRgb, int> histogram;
    int white = 0;
    int black = 0;
    int total = 0;
    for (int y = 0; y < image.height(); y += 2) {
        const auto* line = reinterpret_cast<const QRgb*>(image.constScanLine(y));
        for (int x = 0; x < image.width(); x += 2) {
            const QRgb value = line[x];
            ++histogram[value];
            ++total;
            if (value == qRgb(255, 255, 255)) ++white;
            if (value == qRgb(0, 0, 0)) ++black;
        }
    }
    QVector<QPair<int, QRgb>> ranking;
    ranking.reserve(histogram.size());
    for (auto it = histogram.cbegin(); it != histogram.cend(); ++it) {
        ranking.push_back({it.value(), it.key()});
    }
    std::sort(ranking.begin(), ranking.end(),
              [](const auto& left, const auto& right) { return left.first > right.first; });

    const double whitePct = total > 0 ? 100.0 * white / total : 0.0;
    const double blackPct = total > 0 ? 100.0 * black / total : 0.0;
    out << "- " << QFileInfo(path).fileName() << ": " << image.width() << "x"
        << image.height() << ", unique colours " << histogram.size()
        << ", pure white " << QString::number(whitePct, 'f', 2) << " %"
        << ", pure black " << QString::number(blackPct, 'f', 2) << " %\n";
    out << "  dominant:";
    for (int index = 0; index < std::min(6, static_cast<int>(ranking.size())); ++index) {
        out << " " << colorName(QColor(ranking.at(index).second)) << " ("
            << QString::number(100.0 * ranking.at(index).first / total, 'f', 1) << "%)";
    }
    out << "\n";
    if (QFileInfo(path).fileName().contains(QStringLiteral("dark")) && whitePct > 1.0) {
        out << "  WARNING: unexpected pure-white coverage in a dark-theme capture.\n";
    }
}

} // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    model_ = new ProjectModel(this);
    buildUi();
    buildMenus();

    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this,
            &MainWindow::onThemeChanged);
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

    updateThemeChrome();
    rebuildNavIcons();
    navigateTo(static_cast<int>(PageIndex::Overview));

    QSettings settings;
    reducedMotion_ = settings.value(QStringLiteral("ui/reducedMotion"), false).toBool();

    sidebarWidthAnimation_ = new QVariantAnimation(this);
    sidebarWidthAnimation_->setEasingCurve(QEasingCurve::OutCubic);
    sidebarWidthAnimation_->setDuration(reducedMotion_ ? 0 : 200);
    connect(sidebarWidthAnimation_, &QVariantAnimation::valueChanged, this,
            &MainWindow::onSidebarWidthChanged);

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
    workspace->setObjectName(QStringLiteral("workspace"));
    auto* layout = new QHBoxLayout(workspace);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    stack_ = new QStackedWidget(content_);
    stack_->setObjectName(QStringLiteral("pageStack"));
    createPages();

    sidebar_ = createSidebar();
    layout->addWidget(sidebar_);
    layout->addWidget(stack_, 1);
    rootLayout->addWidget(workspace, 1);
    setCentralWidget(content_);

    statusBar()->setSizeGripEnabled(true);
    statusBar()->setObjectName(QStringLiteral("appStatusBar"));
    themeStatus_ = new QLabel(this);
    themeStatus_->setObjectName(QStringLiteral("statusTheme"));
    statusBar()->addPermanentWidget(themeStatus_);

    auto* commandShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+K")), this);
    connect(commandShortcut, &QShortcut::activated, this, &MainWindow::showCommandPalette);
    auto* sidebarShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+B")), this);
    connect(sidebarShortcut, &QShortcut::activated, this, &MainWindow::toggleSidebar);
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
    auto* fea = new FEAPage(model_);
    auto* demo = new DemoResultsPage(model_);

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
    addPage(fea, QStringLiteral("FEA Integration"));
    addPage(demo, QStringLiteral("Classroom Demo"));

    connect(settings, &SettingsPage::reducedMotionChanged, this,
            &MainWindow::setReducedMotion);

    for (auto* page : pages_) {
        connect(page, &PageWidget::navigateRequested, this,
                [this](int index) { navigateTo(index); });
    }
}

void MainWindow::addPage(PageWidget* page, const QString& title) {
    auto* scroll = new QScrollArea(stack_);
    scroll->setObjectName(QStringLiteral("pageScroll"));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->viewport()->setObjectName(QStringLiteral("pageViewport"));
    scroll->viewport()->setAutoFillBackground(false);

    page->setObjectName(QStringLiteral("pageCanvas"));
    page->setAttribute(Qt::WA_StyledBackground, true);
    scroll->setWidget(page);
    scroll->setAccessibleName(title);
    stack_->addWidget(scroll);
    pageScrolls_.push_back(scroll);
    pages_.push_back(page);
}

QWidget* MainWindow::createSidebar() {
    auto* sidebar = new QFrame(this);
    sidebar->setObjectName(QStringLiteral("sidebar"));
    sidebar->setFixedWidth(metrics().sidebarWidth);
    sidebar->setProperty("collapsed", false);
    auto* layout = new QVBoxLayout(sidebar);
    layout->setContentsMargins(0, 18, 0, 12);
    layout->setSpacing(2);

    auto* brandRow = new QHBoxLayout;
    brandRow->setContentsMargins(18, 0, 14, 0);
    brandRow->setSpacing(11);
    sidebarLogo_ = new QLabel(sidebar);
    const QIcon icon(QStringLiteral(":/resources/branding/symbol.svg"));
    if (!icon.isNull()) {
        sidebarLogo_->setPixmap(icon.pixmap(34, 34));
    }
    brandRow->addWidget(sidebarLogo_, 0, Qt::AlignVCenter);

    brandText_ = new QWidget(sidebar);
    auto* brandColumn = new QVBoxLayout(brandText_);
    brandColumn->setContentsMargins(0, 0, 0, 0);
    brandColumn->setSpacing(1);
    auto* brand = new QLabel(QStringLiteral("HSA-UQ"), brandText_);
    brand->setObjectName(QStringLiteral("sidebarBrand"));
    auto* subtitle = new QLabel(QStringLiteral("Hot-Spot Analysis\nUncertainty Quantification"),
                                brandText_);
    subtitle->setObjectName(QStringLiteral("sidebarSubtitle"));
    brandColumn->addWidget(brand);
    brandColumn->addWidget(subtitle);
    brandRow->addWidget(brandText_, 1);
    layout->addLayout(brandRow);
    layout->addSpacing(14);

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
            label->setObjectName(QStringLiteral("navGroupLabel"));
            navLayout->addWidget(label);
            navGroupLabels_.push_back(label);
        }
        auto* button = new QPushButton(sidebar);
        button->setObjectName(QStringLiteral("navButton"));
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
        button->setIconSize(QSize(20, 20));
        button->setAccessibleName(
            QCoreApplication::translate("MainWindow", definition.title));
        button->setToolTip(QCoreApplication::translate("MainWindow", definition.title));
        button->setText(
            QCoreApplication::translate("MainWindow", definition.title));
        group->addButton(button, index);
        navLayout->addWidget(button);
        navButtons_.push_back(button);
        button->setProperty("hovered", false);
        button->installEventFilter(this);
        connect(button, &QPushButton::clicked, this, [this, index] { navigateTo(index); });
    }
    applySidebarCollapsed();
    layout->addLayout(navLayout);
    layout->addStretch();

    versionLabel_ = new QLabel(
        QStringLiteral("Version %1\nC++20 + Qt 6 · IIW type a")
            .arg(QString::fromLatin1(kApplicationVersion)),
        sidebar);
    versionLabel_->setObjectName(QStringLiteral("sidebarVersion"));
    versionLabel_->setContentsMargins(18, 8, 12, 0);
    layout->addWidget(versionLabel_);
    return sidebar;
}

QWidget* MainWindow::createTopToolbar() {
    auto* toolbar = new QFrame(this);
    toolbar->setObjectName(QStringLiteral("topToolbar"));
    toolbar->setFixedHeight(metrics().toolbarHeight);
    auto* layout = new QHBoxLayout(toolbar);
    layout->setContentsMargins(14, 8, 14, 8);
    layout->setSpacing(8);

    auto* collapse = new QPushButton(toolbar);
    collapse->setObjectName(QStringLiteral("toolbarIconButton"));
    collapse->setToolTip(QStringLiteral("Collapse navigation (Ctrl+B)"));
    collapse->setFixedWidth(38);
    collapse->setIcon(menuGlyph(hsa::gui::palette().textSecondary));
    collapse->setIconSize(QSize(16, 16));
    collapse->setAccessibleName(QStringLiteral("Collapse navigation"));
    layout->addWidget(collapse);
    connect(collapse, &QPushButton::clicked, this, &MainWindow::toggleSidebar);

    breadcrumb_ = new QLabel(toolbar);
    breadcrumb_->setObjectName(QStringLiteral("toolbarBreadcrumb"));
    layout->addWidget(breadcrumb_, 1);

    auto* search = new QPushButton(QStringLiteral("Search or command   Ctrl+K"), toolbar);
    search->setObjectName(QStringLiteral("toolbarSearch"));
    search->setMinimumWidth(240);
    search->setCursor(Qt::PointingHandCursor);
    layout->addWidget(search);
    connect(search, &QPushButton::clicked, this, &MainWindow::showCommandPalette);

    themeButton_ = new QPushButton(toolbar);
    themeButton_->setObjectName(QStringLiteral("toolbarTheme"));
    themeButton_->setCursor(Qt::PointingHandCursor);
    themeButton_->setIconSize(QSize(16, 16));
    layout->addWidget(themeButton_);
    connect(themeButton_, &QPushButton::clicked, this, &MainWindow::toggleTheme);

    return toolbar;
}

void MainWindow::toggleSidebar() {
    sidebarCollapsed_ = !sidebarCollapsed_;
    applySidebarCollapsed();
}

void MainWindow::setReducedMotion(bool enabled) {
    reducedMotion_ = enabled;
    QSettings settings;
    settings.setValue(QStringLiteral("ui/reducedMotion"), enabled);
    if (sidebarWidthAnimation_ != nullptr) {
        sidebarWidthAnimation_->setDuration(enabled ? 0 : 200);
    }
}

void MainWindow::animateSidebarWidth(int targetWidth) {
    if (sidebar_ == nullptr || sidebarWidthAnimation_ == nullptr) return;
    if (sidebarWidthAnimation_->state() == QAbstractAnimation::Running) {
        sidebarWidthAnimation_->stop();
    }
    sidebarWidthAnimation_->setStartValue(static_cast<qreal>(sidebar_->width()));
    sidebarWidthAnimation_->setEndValue(static_cast<qreal>(targetWidth));
    sidebarWidthAnimation_->start();
}

void MainWindow::onSidebarWidthChanged(const QVariant& value) {
    if (sidebar_ == nullptr) return;
    sidebar_->setFixedWidth(value.toInt());
}

void MainWindow::animateNavButtonHover(QPushButton* button, qreal targetLevel) {
    if (button == nullptr || reducedMotion_) {
        button->setProperty("hovered", targetLevel > 0.5);
        button->style()->unpolish(button);
        button->style()->polish(button);
        button->update();
        return;
    }

    auto it = navHoverLevels_.find(button);
    qreal currentLevel = (it != navHoverLevels_.end()) ? *it : 0.0;

    auto animIt = navHoverAnimations_.find(button);
    if (animIt != navHoverAnimations_.end() && animIt.value()->state() == QAbstractAnimation::Running) {
        animIt.value()->stop();
    }

    auto* anim = new QVariantAnimation(button);
    anim->setStartValue(currentLevel);
    anim->setEndValue(targetLevel);
    anim->setDuration(140);
    anim->setEasingCurve(QEasingCurve::OutCubic);

    navHoverLevels_[button] = targetLevel;
    navHoverAnimations_[button] = anim;

    connect(anim, &QVariantAnimation::valueChanged, this, [this, button](const QVariant& value) {
        qreal level = value.toReal();
        navHoverLevels_[button] = level;
        button->setProperty("hovered", level > 0.5);
        button->style()->unpolish(button);
        button->style()->polish(button);
        button->update();
    });

    connect(anim, &QVariantAnimation::finished, [this, button, anim]() {
        navHoverAnimations_.remove(button);
        anim->deleteLater();
    });

    anim->start();
}

bool MainWindow::eventFilter(QObject* obj, QEvent* event) {
    auto* button = qobject_cast<QPushButton*>(obj);
    if (button == nullptr || !navButtons_.contains(button)) return QMainWindow::eventFilter(obj, event);

    if (event->type() == QEvent::Enter) {
        animateNavButtonHover(button, 1.0);
        return true;
    }
    if (event->type() == QEvent::Leave) {
        animateNavButtonHover(button, 0.0);
        return true;
    }
    return QMainWindow::eventFilter(obj, event);
}

void MainWindow::applySidebarCollapsed() {
    if (sidebar_ == nullptr) return;

    const int targetWidth = sidebarCollapsed_ ? metrics().sidebarCollapsedWidth
                                              : metrics().sidebarWidth;

    if (reducedMotion_) {
        sidebar_->setFixedWidth(targetWidth);
    } else {
        animateSidebarWidth(targetWidth);
    }

    sidebar_->setProperty("collapsed", sidebarCollapsed_);
    sidebar_->style()->unpolish(sidebar_);
    sidebar_->style()->polish(sidebar_);
    sidebar_->update();

    if (brandText_ != nullptr) brandText_->setVisible(!sidebarCollapsed_);
    for (auto* label : navGroupLabels_) label->setVisible(!sidebarCollapsed_);
    if (versionLabel_ != nullptr) versionLabel_->setVisible(!sidebarCollapsed_);

    for (int index = 0; index < navButtons_.size(); ++index) {
        auto* button = navButtons_.at(index);
        const QString title =
            QCoreApplication::translate("MainWindow", kPageDefinitions[index].title);
        button->setText(sidebarCollapsed_ ? QString() : title);
        button->setToolTip(title);
    }
}

void MainWindow::toggleTheme() {
    ThemeManager::instance().toggle();
}

void MainWindow::onThemeChanged(ThemeMode mode) {
    Q_UNUSED(mode);
    updateThemeChrome();
    rebuildNavIcons();
    for (auto* page : pages_) page->refresh();
}

void MainWindow::rebuildNavIcons() {
    const Palette& p = hsa::gui::palette();
    for (int index = 0; index < navButtons_.size(); ++index) {
        navButtons_.at(index)->setIcon(navIcon(index, p));
    }
}

void MainWindow::updateThemeChrome() {
    const ThemeMode mode = currentTheme();
    const Palette& p = hsa::gui::palette();
    if (themeButton_ != nullptr) {
        themeButton_->setText(mode == ThemeMode::Dark ? QStringLiteral("Light theme")
                                                      : QStringLiteral("Dark theme"));
        themeButton_->setIcon(themeIcon(mode, p));
        themeButton_->setAccessibleName(
            mode == ThemeMode::Dark ? QStringLiteral("Switch to light theme")
                                    : QStringLiteral("Switch to dark theme"));
    }
    if (themeStatus_ != nullptr) {
        themeStatus_->setText(
            mode == ThemeMode::Dark ? QStringLiteral("Dark theme") : QStringLiteral("Light theme"));
    }
    if (themeAction_ != nullptr) {
        themeAction_->setText(
            mode == ThemeMode::Dark ? QStringLiteral("Switch to Light Theme")
                                    : QStringLiteral("Switch to Dark Theme"));
    }
}

void MainWindow::showCommandPalette() {
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("HSA-UQ Commands"));
    dialog.setObjectName(QStringLiteral("commandPaletteDialog"));
    dialog.resize(620, 430);
    auto* layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(18, 18, 18, 18);
    layout->setSpacing(10);
    auto* heading = new QLabel(QStringLiteral("Find a page or command"), &dialog);
    heading->setObjectName(QStringLiteral("sectionTitle"));
    layout->addWidget(heading);
    auto* search = new QLineEdit(&dialog);
    search->setPlaceholderText(QStringLiteral("Type to filter…"));
    search->setClearButtonEnabled(true);
    layout->addWidget(search);
    auto* list = new QListWidget(&dialog);
    list->setObjectName(QStringLiteral("commandPalette"));
    list->setAlternatingRowColors(false);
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
    entries.push_back({QStringLiteral("Toggle light/dark theme"), QStringLiteral("Command"), -1});
    entries.push_back({QStringLiteral("Open project"), QStringLiteral("Command"), -2});
    entries.push_back({QStringLiteral("Save project"), QStringLiteral("Command"), -3});
    entries.push_back({QStringLiteral("About HSA-UQ"), QStringLiteral("Command"), -4});
    entries.push_back(
        {QStringLiteral("Run classroom demo"), QStringLiteral("Command"), -5});
    entries.push_back(
        {QStringLiteral("Reset classroom demo"), QStringLiteral("Command"), -6});
    entries.push_back(
        {QStringLiteral("Open classroom demo report"), QStringLiteral("Command"), -7});

    auto refreshList = [&]() {
        list->clear();
        const QString query = search->text().trimmed().toLower();
        for (const auto& entry : entries) {
            if (!query.isEmpty() && !entry.title.toLower().contains(query) &&
                !entry.kind.toLower().contains(query)) {
                continue;
            }
            auto* item = new QListWidgetItem(
                QStringLiteral("%1    %2").arg(entry.title, entry.kind), list);
            item->setData(Qt::UserRole, entry.page);
        }
        if (list->count() > 0) list->setCurrentRow(0);
    };
    refreshList();

    connect(search, &QLineEdit::textChanged, &dialog, [&](const QString&) { refreshList(); });
    connect(search, &QLineEdit::returnPressed, &dialog, [&] {
        if (list->currentItem() != nullptr) dialog.accept();
    });
    connect(list, &QListWidget::itemActivated, &dialog,
            [&dialog](QListWidgetItem*) { dialog.accept(); });
    connect(&dialog, &QDialog::accepted, &dialog, [&] {
        if (list->currentItem() == nullptr) return;
        const int action = list->currentItem()->data(Qt::UserRole).toInt();
        if (action >= 0) {
            navigateTo(action);
        } else if (action == -1) {
            toggleTheme();
        } else if (action == -2) {
            openProjectDialog();
        } else if (action == -3) {
            saveProjectDialog();
        } else if (action == -4) {
            showAbout();
        } else if (action == -5) {
            runClassroomDemo();
        } else if (action == -6) {
            resetClassroomDemo();
        } else if (action == -7) {
            openClassroomReport();
        }
    });
    search->setFocus();
    dialog.exec();
}

void MainWindow::runClassroomDemo() {
    QApplication::setOverrideCursor(Qt::WaitCursor);
    QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
    QString error;
    const bool ok = model_->runClassroomDemo(&error);
    QApplication::restoreOverrideCursor();
    if (!ok) {
        QMessageBox::warning(this, QStringLiteral("Classroom demonstration"),
                             error.isEmpty() ? QStringLiteral("The demonstration failed.")
                                             : error);
        return;
    }
    navigateTo(static_cast<int>(PageIndex::DemoResults));
    refreshCurrent();
    statusBar()->showMessage(
        QStringLiteral("Classroom demonstration completed: four real engine runs and an "
                       "offline report were written to the isolated demo workspace."),
        10000);
}

void MainWindow::resetClassroomDemo() {
    if (model_->classroomDemo() == nullptr) {
        statusBar()->showMessage(
            QStringLiteral("No classroom demonstration result is loaded in this session."), 6000);
        return;
    }
    const auto answer = QMessageBox::question(
        this, QStringLiteral("Reset classroom demonstration"),
        QStringLiteral("Remove the isolated ClassroomDemo workspace and its reports? "
                       "User projects and datasets are not affected."));
    if (answer != QMessageBox::Yes) return;
    model_->resetClassroomDemo();
    statusBar()->showMessage(
        QStringLiteral("Classroom demonstration workspace removed."), 6000);
}

void MainWindow::openClassroomReport() {
    const auto* demo = model_->classroomDemo();
    if (demo == nullptr) {
        QMessageBox::information(
            this, QStringLiteral("Classroom demonstration"),
            QStringLiteral("Run the classroom demonstration first. No report exists yet."));
        return;
    }
    QDesktopServices::openUrl(QUrl::fromLocalFile(toQString(demo->reportPath)));
}

void MainWindow::buildMenus() {
    auto* file = menuBar()->addMenu(QStringLiteral("&File"));
    auto* openAction = file->addAction(QStringLiteral("Open Project…"));
    openAction->setShortcut(QKeySequence::Open);
    connect(openAction, &QAction::triggered, this, [this] { openProjectDialog(); });
    auto* saveAction = file->addAction(QStringLiteral("Save Project As…"));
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
    assessment->addSeparator();
    auto* demoRunAction = assessment->addAction(QStringLiteral("Run Classroom Demo"));
    demoRunAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+D")));
    connect(demoRunAction, &QAction::triggered, this, &MainWindow::runClassroomDemo);
    auto* demoResetAction = assessment->addAction(QStringLiteral("Reset Classroom Demo"));
    connect(demoResetAction, &QAction::triggered, this, &MainWindow::resetClassroomDemo);
    auto* demoReportAction = assessment->addAction(QStringLiteral("Open Classroom Demo Report"));
    connect(demoReportAction, &QAction::triggered, this, &MainWindow::openClassroomReport);
    auto* demoPageAction = assessment->addAction(QStringLiteral("Go to Classroom Demo"));
    connect(demoPageAction, &QAction::triggered, this, [this] {
        navigateTo(static_cast<int>(PageIndex::DemoResults));
    });

    auto* view = menuBar()->addMenu(QStringLiteral("&View"));
    for (int index = 0; index < static_cast<int>(kPageDefinitions.size()); ++index) {
        auto* action = view->addAction(QCoreApplication::translate(
            "MainWindow", kPageDefinitions[static_cast<std::size_t>(index)].title));
        connect(action, &QAction::triggered, this, [this, index] { navigateTo(index); });
    }
    view->addSeparator();
    auto* sidebarAction = view->addAction(QStringLiteral("Toggle Navigation"));
    sidebarAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+B")));
    connect(sidebarAction, &QAction::triggered, this, &MainWindow::toggleSidebar);
    themeAction_ = view->addAction(QStringLiteral("Switch to Dark Theme"));
    themeAction_->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+T")));
    connect(themeAction_, &QAction::triggered, this, &MainWindow::toggleTheme);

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
    if (index < pageScrolls_.size() && pageScrolls_.at(index) != nullptr &&
        pageScrolls_.at(index)->verticalScrollBar() != nullptr) {
        pageScrolls_.at(index)->verticalScrollBar()->setValue(0);
    }
    pages_.at(index)->refresh();
    // Pages may create combo boxes during refresh; tag and polish their
    // detached popup views now so the first open has correct metrics.
    ThemeManager::instance().configurePopupWidgets();
    if (breadcrumb_ != nullptr) {
        const auto& definition = kPageDefinitions[static_cast<std::size_t>(index)];
        breadcrumb_->setText(
            QStringLiteral("%1   /   %2")
                .arg(QCoreApplication::translate("MainWindow", definition.group),
                     QCoreApplication::translate("MainWindow", definition.title)));
    }
}

void MainWindow::showPage(int index) {
    navigateTo(index);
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

void MainWindow::captureUi(const QString& directory) {
    QDir().mkpath(directory);
    const ThemeMode originalTheme = currentTheme();
    const QSize originalSize = size();
    resize(1920, 1080);
    settleUi();

    struct Shot {
        int page;
        const char* name;
    };
    const std::array<Shot, 5> shots{{
        {static_cast<int>(PageIndex::Overview), "overview"},
        {static_cast<int>(PageIndex::ImportDataset), "dataset-import"},
        {static_cast<int>(PageIndex::Configuration), "assessment-configuration"},
        {static_cast<int>(PageIndex::Results), "results"},
        {static_cast<int>(PageIndex::Settings), "settings"},
    }};

    QString popupDiagnostics;

    for (ThemeMode mode : {ThemeMode::Light, ThemeMode::Dark}) {
        ThemeManager::instance().apply(mode);
        settleUi();
        const QString suffix = mode == ThemeMode::Dark ? QStringLiteral("dark")
                                                       : QStringLiteral("light");
        for (const auto& shot : shots) {
            showPage(shot.page);
            settleUi();
            const QString path = QDir(directory).filePath(
                QStringLiteral("%1-%2.png").arg(QString::fromLatin1(shot.name), suffix));
            grab().save(path);
        }

        // Dropdown evidence: open a real combo popup on the configuration page.
        showPage(static_cast<int>(PageIndex::Configuration));
        settleUi();
        const auto combos =
            pages_.at(static_cast<int>(PageIndex::Configuration))->findChildren<QComboBox*>();
        for (auto* combo : combos) {
            if (!combo->isVisible() || combo->count() == 0) continue;
            combo->setFocus();
            popupDiagnostics += QStringLiteral(
                                    "- %1 pre-show: viewName=%2 viewSize=%3x%4 rowHint=%5 "
                                    "delegate=%6\n")
                                    .arg(suffix)
                                    .arg(combo->view() != nullptr ? combo->view()->objectName()
                                                                  : QStringLiteral("<null>"))
                                    .arg(combo->view() != nullptr ? combo->view()->width() : 0)
                                    .arg(combo->view() != nullptr ? combo->view()->height() : 0)
                                    .arg(combo->view() != nullptr ? combo->view()->sizeHintForRow(0) : 0)
                                    .arg(combo->view() != nullptr && combo->view()->itemDelegate() != nullptr
                                             ? QString::fromLatin1(combo->view()
                                                                       ->itemDelegate()
                                                                       ->metaObject()
                                                                       ->className())
                                             : QStringLiteral("<none>"));
            combo->showPopup();
            settleUi();
            QAbstractItemView* view = combo->view();
            if (view != nullptr) {
                QWidget* popup = view->window() != view ? view->window() : view;
                const QImage popupImage = popup->grab().toImage();
                // Composite the detached popup window over the page so the evidence shows the
                // closed control together with its open list, cropped to the relevant region.
                QImage windowImage = grab().toImage();
                const qreal dpr = windowImage.devicePixelRatio();
                const QPoint popupOffset =
                    popup->mapToGlobal(QPoint(0, 0)) - mapToGlobal(QPoint(0, 0));
                const QPoint comboOffset =
                    combo->mapToGlobal(QPoint(0, 0)) - mapToGlobal(QPoint(0, 0));
                QImage popupPixels = popupImage;
                popupPixels.setDevicePixelRatio(1);
                windowImage.setDevicePixelRatio(1);
                QPainter overlay(&windowImage);
                overlay.drawImage(popupOffset * dpr, popupPixels);
                overlay.end();
                const QRect popupRect(QPoint(qRound(popupOffset.x() * dpr),
                                             qRound(popupOffset.y() * dpr)),
                                      popupPixels.size());
                const QRect comboRect(QPoint(qRound(comboOffset.x() * dpr),
                                             qRound(comboOffset.y() * dpr)),
                                      combo->size() * dpr);
                const int margin = qRound(12 * dpr);
                QRect shotRect = popupRect.united(comboRect);
                shotRect.adjust(-margin, -margin, margin, margin);
                shotRect = shotRect.intersected(windowImage.rect());
                windowImage.copy(shotRect).save(
                    QDir(directory).filePath(QStringLiteral("dropdown-%1.png").arg(suffix)));
                const QModelIndex first = view->model() != nullptr
                                              ? view->model()->index(0, 0, view->rootIndex())
                                              : QModelIndex();
                const QModelIndex last =
                    view->model() != nullptr
                        ? view->model()->index(view->model()->rowCount(view->rootIndex()) - 1, 0,
                                               view->rootIndex())
                        : QModelIndex();
                const QRect firstRect = first.isValid() ? view->visualRect(first) : QRect();
                const QRect lastRect = last.isValid() ? view->visualRect(last) : QRect();
                popupDiagnostics += QStringLiteral(
                                        "- %1: combo=%2x%3 view=%4x%5 viewport=%6x%7 "
                                        "items=%8 firstRow=%9 lastBottom=%10 name=%11 "
                                        "paletteBase=%12 paletteText=%13 captured=%14x%15 "
                                        "comboGlobal=%16,%17 screen=%18x%19 container=%20\n")
                                        .arg(suffix)
                                        .arg(combo->width())
                                        .arg(combo->height())
                                        .arg(view->width())
                                        .arg(view->height())
                                        .arg(view->viewport() != nullptr ? view->viewport()->width()
                                                                         : 0)
                                        .arg(view->viewport() != nullptr ? view->viewport()->height()
                                                                         : 0)
                                        .arg(combo->count())
                                        .arg(firstRect.height())
                                        .arg(lastRect.bottom())
                                        .arg(view->objectName())
                                        .arg(colorName(view->palette().color(QPalette::Base)))
                                        .arg(colorName(view->palette().color(QPalette::Text)))
                                        .arg(popupImage.width())
                                        .arg(popupImage.height())
                                        .arg(combo->mapToGlobal(QPoint(0, 0)).x())
                                        .arg(combo->mapToGlobal(QPoint(0, 0)).y())
                                        .arg(screen() != nullptr ? screen()->availableGeometry().width()
                                                                 : 0)
                                        .arg(screen() != nullptr ? screen()->availableGeometry().height()
                                                                 : 0)
                                        .arg(view->window() != view
                                                 ? QStringLiteral("%1 %2x%3")
                                                       .arg(QString::fromLatin1(
                                                           view->window()->metaObject()->className()))
                                                       .arg(view->window()->width())
                                                       .arg(view->window()->height())
                                                 : QStringLiteral("<self>"));
            }
            combo->hidePopup();
            settleUi();
            break;
        }

        // Menu evidence: grab the real File menu, including separators.
        if (!menuBar()->actions().isEmpty()) {
            if (QMenu* menu = menuBar()->actions().first()->menu()) {
                menu->popup(mapToGlobal(QPoint(16, menuBar()->height())));
                settleUi();
                const QString name = mode == ThemeMode::Dark
                                         ? QStringLiteral("main-menu-dark.png")
                                         : QStringLiteral("main-menu.png");
                menu->grab().save(QDir(directory).filePath(name));
                menu->close();
                settleUi();
            }
        }
    }

    ThemeManager::instance().apply(originalTheme);
    resize(originalSize);
    settleUi();

    QFile report(QDir(directory).filePath(QStringLiteral("capture-report.txt")));
    if (report.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&report);
        out << "HSA-UQ UI capture report\n";
        out << "Generated: " << QDateTime::currentDateTime().toString(Qt::ISODate) << "\n";
        out << "Resolution: 1920x1080 (widget grab, not screen capture)\n";
        out << "Themes: light and dark\n\n";
        out << "Pixel diagnostics\n";
        const auto files = QDir(directory).entryList({QStringLiteral("*.png")}, QDir::Files,
                                                     QDir::Name);
        for (const QString& name : files) {
            analyzeImage(QDir(directory).filePath(name), out);
        }
        if (!popupDiagnostics.isEmpty()) {
            out << "\nDropdown popup diagnostics\n";
            out << popupDiagnostics;
        }
        out << "\nInterpretation\n";
        out << "- Dark-theme captures flagged with WARNING contain more than 1% pure "
               "white pixels, which would indicate an unstyled surface.\n";
        out << "- Table, chart and control colours are token-driven; see "
               "contrast-report.txt for WCAG ratios.\n";
    }
}

void MainWindow::dumpUi(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return;
    QTextStream out(&file);
    const Palette& p = hsa::gui::palette();
    out << "HSA-UQ widget dump\n";
    out << "theme=" << themeDisplayName(currentTheme()) << "\n";
    out << "window=" << width() << "x" << height() << "\n\n";
    out << "Semantic tokens\n";
    out << "window=" << colorName(p.windowBackground)
        << " surface=" << colorName(p.surface)
        << " surfaceSecondary=" << colorName(p.surfaceSecondary)
        << " surfaceTertiary=" << colorName(p.surfaceTertiary) << "\n";
    out << "textPrimary=" << colorName(p.textPrimary)
        << " textSecondary=" << colorName(p.textSecondary)
        << " textMuted=" << colorName(p.textMuted)
        << " border=" << colorName(p.border)
        << " borderControl=" << colorName(p.borderControl) << "\n";
    out << "primary=" << colorName(p.primary)
        << " selection=" << colorName(p.selection)
        << " menuBackground=" << colorName(p.menuBackground)
        << " menuSelection=" << colorName(p.menuSelection) << "\n\n";

    QHash<QString, int> objectNames;
    std::function<void(QWidget*, int)> walk = [&](QWidget* parent, int depth) {
        const auto children = parent->findChildren<QWidget*>(QString(), Qt::FindDirectChildrenOnly);
        for (QWidget* child : children) {
            const QString name = child->objectName();
            if (!name.isEmpty()) objectNames[name] += 1;
            out << QString(depth * 2, QLatin1Char(' ')) << child->metaObject()->className()
                << " \"" << name << "\""
                << " geo=" << child->x() << "," << child->y() << " " << child->width()
                << "x" << child->height()
                << (child->isVisible() ? " visible" : " hidden")
                << " win=" << colorName(child->palette().color(QPalette::Window))
                << " base=" << colorName(child->palette().color(QPalette::Base))
                << " text=" << colorName(child->palette().color(QPalette::Text))
                << " fontPt=" << QString::number(child->font().pointSizeF(), 'f', 1)
                << "\n";
            walk(child, depth + 1);
        }
    };
    walk(this, 0);

    out << "\nDuplicate object names\n";
    bool duplicates = false;
    for (auto it = objectNames.cbegin(); it != objectNames.cend(); ++it) {
        if (it.value() > 1) {
            duplicates = true;
            out << "- " << it.key() << " x" << it.value() << "\n";
        }
    }
    if (!duplicates) out << "- none\n";

    // Explicit artifact probe: sample the band immediately below the toolbar in
    // both themes. The toolbar is a child of contentArea, so its geometry must
    // be mapped into window coordinates before sampling. A light strip under a
    // dark toolbar would be an unstyled viewport and is easy to spot here.
    if (topToolbar_ != nullptr) {
        out << "\nToolbar artifact probe\n";
        const ThemeMode originalTheme = currentTheme();
        for (ThemeMode mode : {ThemeMode::Light, ThemeMode::Dark}) {
            ThemeManager::instance().apply(mode, false);
            settleUi();
            const QImage image = grab().toImage();
            const QPoint toolbarBottom =
                topToolbar_->mapTo(this, QPoint(0, topToolbar_->height()));
            const int y = toolbarBottom.y() + 3;
            const qreal dpr = image.devicePixelRatio();
            const std::array<int, 3> xPositions{128, width() / 3, width() / 2};
            out << "- " << themeDisplayName(mode) << " y=" << y
                << " dpr=" << QString::number(dpr, 'f', 2);
            for (const int x : xPositions) {
                const QPoint point(qRound(x * dpr), qRound(y * dpr));
                if (image.valid(point)) {
                    out << " x" << x << "=" << colorName(image.pixelColor(point));
                }
            }
            out << "\n";
        }
        ThemeManager::instance().apply(originalTheme, false);
        settleUi();
    }
}

} // namespace hsa::gui
