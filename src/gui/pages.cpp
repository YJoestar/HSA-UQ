#include "gui/pages.hpp"

#include "gui/mesh_viewer.hpp"
#include "gui/plot_widget.hpp"
#include "gui/theme.hpp"
#include "gui/theme/ThemeManager.hpp"
#include "gui/widgets.hpp"
#include "hsa/serialization.hpp"
#include "hsa/sn_curve.hpp"
#include "hsa/version.hpp"

#include <QAbstractItemView>
#include <QApplication>
#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QCoreApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProcess>
#include <QProcessEnvironment>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QSpinBox>
#include <QStandardPaths>
#include <QStringList>
#include <QStyle>
#include <QSysInfo>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextCursor>
#include <QTime>
#include <QUrl>
#include <QVBoxLayout>
#include <QSettings>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <limits>

#ifndef HSA_UQ_SOURCE_DIR
#define HSA_UQ_SOURCE_DIR "."
#endif

namespace hsa::gui {
namespace {

constexpr double kRatios[4] = {0.4, 0.9, 1.0, 1.4};

QString sourceRoot() {
    return QString::fromUtf8(HSA_UQ_SOURCE_DIR);
}

QString firstExistingFile(const QStringList& candidates) {
    for (const QString& candidate : candidates) {
        const QFileInfo info(candidate);
        if (info.isFile()) return info.absoluteFilePath();
    }
    return {};
}

QString pythonExecutable() {
    const QString root = sourceRoot();
    const QString configured = firstExistingFile(
        {QDir(root).filePath(QStringLiteral(".venv-py311/Scripts/python.exe")),
         QDir(root).filePath(QStringLiteral(".venv/Scripts/python.exe")),
         QDir(root).filePath(QStringLiteral("CQ/.venv/Scripts/python.exe"))});
    if (!configured.isEmpty()) return configured;
    QString path = QStandardPaths::findExecutable(QStringLiteral("python"));
    if (path.isEmpty()) path = QStandardPaths::findExecutable(QStringLiteral("python3"));
    return path;
}

QString assessmentCliExecutable() {
    const QString root = sourceRoot();
    QString path = firstExistingFile(
        {QDir(root).filePath(QStringLiteral("build/release/bin/hsa-uq-cli.exe")),
         QDir(root).filePath(QStringLiteral("build/debug/bin/hsa-uq-cli.exe")),
         QDir(QCoreApplication::applicationDirPath())
             .filePath(QStringLiteral("hsa-uq-cli.exe"))});
    if (!path.isEmpty()) return path;
    return QStandardPaths::findExecutable(QStringLiteral("hsa-uq-cli"));
}

QString feaPipelinePath() {
    return QDir(sourceRoot()).filePath(QStringLiteral("fea/pipeline.py"));
}

QString methodName(const std::string& id) {
    if (id == "linear_iiw") return QStringLiteral("IIW linear");
    if (id == "quadratic_iiw") return QStringLiteral("IIW quadratic");
    if (id == "comparison") return QStringLiteral("Linear / quadratic comparison");
    return QString::fromStdString(id);
}

QString ratioText(double ratio) {
    return QStringLiteral("x/t = %1").arg(QString::number(ratio, 'g', 4));
}

QString ratioListText(const std::vector<double>& ratios) {
    QStringList parts;
    for (double ratio : ratios) parts << QString::number(ratio, 'g', 4);
    return parts.join(QStringLiteral(", "));
}

QPushButton* primaryButton(const QString& text, QWidget* parent = nullptr) {
    auto* button = new QPushButton(text, parent);
    button->setProperty("primary", true);
    return button;
}

void repolish(QWidget* widget) {
    if (widget == nullptr) return;
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
    widget->update();
}

QFormLayout* makeForm() {
    auto* form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setFormAlignment(Qt::AlignLeft | Qt::AlignTop);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form->setHorizontalSpacing(18);
    form->setVerticalSpacing(9);
    return form;
}

QWidget* makeMetricRow(const QVector<QWidget*>& cards) {
    auto* row = new QWidget;
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);
    for (auto* card : cards) layout->addWidget(card);
    return row;
}

QWidget* makeButtonRow(const QVector<QPushButton*>& buttons) {
    auto* row = new QWidget;
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);
    for (auto* button : buttons) layout->addWidget(button);
    layout->addStretch();
    return row;
}

QWidget* makeWizardStepStrip(int activeStep) {
    auto* strip = new QWidget;
    auto* layout = new QHBoxLayout(strip);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(6);
    const QStringList labels{
        QStringLiteral("1  Project"),
        QStringLiteral("2  Dataset"),
        QStringLiteral("3  Geometry"),
        QStringLiteral("4  Extrapolation"),
        QStringLiteral("5  Fatigue"),
        QStringLiteral("6  Review"),
    };
    for (int index = 0; index < labels.size(); ++index) {
        auto* step = new QLabel(labels[index], strip);
        step->setAlignment(Qt::AlignCenter);
        step->setMinimumHeight(34);
        step->setObjectName(index == activeStep ? QStringLiteral("wizardStepActive")
                                                 : QStringLiteral("wizardStep"));
        layout->addWidget(step);
    }
    return strip;
}

void setNoteStyle(QLabel* label, const QString& text, const QString& kind) {
    if (label == nullptr) return;
    label->setText(text);
    label->setObjectName(kind);
    label->setWordWrap(true);
    repolish(label);
}

void addBullet(QVBoxLayout* layout, const QString& heading, const QString& body) {
    auto* label = new QLabel(QStringLiteral("<b>%1</b><br>%2")
                                 .arg(heading.toHtmlEscaped(), body.toHtmlEscaped()));
    label->setWordWrap(true);
    label->setTextFormat(Qt::RichText);
    layout->addWidget(label);
}

QVector<double> toQVector(const std::vector<double>& values) {
    QVector<double> output;
    output.reserve(static_cast<int>(values.size()));
    for (double value : values) output.push_back(value);
    return output;
}

std::vector<std::string> availableColumns(const ProjectModel& model) {
    std::vector<std::string> columns;
    for (const auto& header : model.headers()) columns.push_back(header.toStdString());
    return columns;
}

void clearLayout(QLayout* layout) {
    if (layout == nullptr) return;
    while (QLayoutItem* item = layout->takeAt(0)) {
        if (QWidget* widget = item->widget()) {
            widget->setParent(nullptr);
            widget->deleteLater();
        } else if (QLayout* child = item->layout()) {
            clearLayout(child);
        }
        delete item;
    }
}

PlotSeries seriesFromValues(const QString& name, const std::vector<double>& x,
                            const std::vector<double>& y, const QColor& color,
                            bool points = false, bool dashed = false) {
    PlotSeries series;
    series.name = name;
    series.color = color;
    series.x = toQVector(x);
    series.y = toQVector(y);
    series.drawPoints = points;
    series.dashed = dashed;
    return series;
}

QString relativeTime(const QString& iso) {
    const QDateTime time = QDateTime::fromString(iso, Qt::ISODate);
    return time.isValid() ? time.toLocalTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"))
                          : iso;
}

} // namespace

// ---------------------------------------------------------------------------
// PageWidget
// ---------------------------------------------------------------------------
PageWidget::PageWidget(ProjectModel* model, QWidget* parent)
    : QWidget(parent), model_(model) {}

// ---------------------------------------------------------------------------
// Overview
// ---------------------------------------------------------------------------
OverviewPage::OverviewPage(ProjectModel* model, QWidget* parent) : PageWidget(model, parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(30, 24, 30, 32);
    root->setSpacing(16);

    auto* header = new PageHeader(
        QStringLiteral("Overview"),
        QStringLiteral("A traceable engineering workstation for IIW type-a welded-plate "
                       "hot-spot fatigue assessment."),
        this);
    header->setBadge(QStringLiteral("IIW TYPE A"), QStringLiteral("analytical"));
    auto* demo = primaryButton(QStringLiteral("RUN DEMO"), this);
    auto* newButton = new QPushButton(QStringLiteral("New assessment"), this);
    header->actions()->addWidget(demo);
    header->actions()->addWidget(newButton);
    root->addWidget(header);
    root->addWidget(makeNote(
        QStringLiteral("HSA-UQ combines hot-spot extrapolation, a documented four-point "
                       "rainflow count, CA/VA S-N branches, thickness correction and "
                       "Palmgren-Miner damage in one deterministic pipeline. Every result is "
                       "labelled by evidence type; synthetic and FEA data are never presented as "
                       "experimental validation.")));

    auto* methodCard = new MetricCard(this);
    methodCard->setData(QStringLiteral("Hot-spot procedure"), QStringLiteral("IIW type a"),
                        QStringLiteral("Welded plate"));
    auto* snCard = new MetricCard(this);
    snCard->setData(QStringLiteral("S-N framework"), QStringLiteral("FAT 90"),
                    QStringLiteral("m1 = 3, m2 = 5"));
    auto* verificationCard = new MetricCard(this);
    verificationCard->setData(QStringLiteral("Core verification"),
                              QStringLiteral("AV1-AV10"), QStringLiteral("Analytical tests"));
    verification_ = new QLabel(this);
    verification_->setObjectName(QStringLiteral("metricValue"));
    verification_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    auto* verificationBox = new QFrame(this);
    verificationBox->setObjectName(QStringLiteral("metricCard"));
    auto* verificationLayout = new QVBoxLayout(verificationBox);
    verificationLayout->setContentsMargins(14, 12, 14, 12);
    auto* verificationLabel = new QLabel(QStringLiteral("CORE CHECKS"));
    verificationLabel->setObjectName(QStringLiteral("metricLabel"));
    verificationLayout->addWidget(verificationLabel);
    verificationLayout->addWidget(verification_);
    auto* verificationUnit = new QLabel(QStringLiteral("Deterministic, in-process"));
    verificationUnit->setObjectName(QStringLiteral("metricUnit"));
    verificationLayout->addWidget(verificationUnit);

    auto* evidenceCard = new MetricCard(this);
    evidenceCard->setData(QStringLiteral("Evidence status"), QStringLiteral("Labelled"),
                          QStringLiteral("No experimental claim"));
    root->addWidget(makeMetricRow(
        {methodCard, snCard, verificationBox, evidenceCard}));

    auto* columns = new QHBoxLayout;
    columns->setSpacing(16);

    auto* capabilities = new SectionPanel(
        QStringLiteral("Capability portfolio"),
        QStringLiteral("Scope implemented in this release"));
    addBullet(capabilities->body(), QStringLiteral("Stress recovery"),
              QStringLiteral("IIW linear weights (5/3, -2/3) and quadratic weights "
                             "(63/25, -56/25, 18/25), with Lagrange recomputation for "
                             "non-nominal reference distances."));
    addBullet(capabilities->body(), QStringLiteral("Cycle counting"),
              QStringLiteral("Thesis four-point rainflow with full-cycle and residual "
                             "half-cycle conventions documented explicitly."));
    addBullet(capabilities->body(), QStringLiteral("Fatigue assessment"),
              QStringLiteral("IIW CA and VA branches, knee/cut-off handling, thickness "
                             "correction and Palmgren-Miner damage with per-bin evidence."));
    addBullet(capabilities->body(), QStringLiteral("Sensitivity"),
              QStringLiteral("Deterministic reference-distance sweeping with sampled "
                             "damage bounds and containment diagnostics. This is not a "
                             "probabilistic propagation."));
    addBullet(capabilities->body(), QStringLiteral("Verification and reporting"),
              QStringLiteral("AV1-AV10 analytical checks, GoogleTest regression coverage, "
                             "offline standalone HTML reports and SHA-256 audit logs."));
    columns->addWidget(capabilities, 3);

    auto* evidence = new SectionPanel(QStringLiteral("Evidence ledger"),
                                       QStringLiteral("What the current build does and does not "
                                                      "claim"));
    auto* ledger = new QVBoxLayout;
    ledger->setSpacing(8);
    auto addLedger = [&](const QString& label, const QString& value, const QString& kind) {
        auto* row = new QHBoxLayout;
        auto* badge = new BadgeLabel(value, kind);
        auto* text = new QLabel(label);
        text->setWordWrap(true);
        row->addWidget(badge);
        row->addWidget(text, 1);
        ledger->addLayout(row);
    };
    addLedger(QStringLiteral("C++20 computational engine and CLI"), QStringLiteral("IMPLEMENTED"),
              QStringLiteral("pass"));
    addLedger(QStringLiteral("Qt 6 desktop workstation"), QStringLiteral("IMPLEMENTED"),
              QStringLiteral("pass"));
    addLedger(QStringLiteral("Synthetic demonstration data"), QStringLiteral("SYNTHETIC"),
              QStringLiteral("synthetic"));
    addLedger(QStringLiteral("CalculiX-derived mesh study"), QStringLiteral("PENDING"),
              QStringLiteral("warn"));
    addLedger(QStringLiteral("Experimental validation"), QStringLiteral("NOT CLAIMED"),
              QStringLiteral("experimental"));
    evidence->body()->addLayout(ledger);
    evidence->body()->addWidget(makeNote(
        QStringLiteral("The verdicts above are evidence labels, not marketing claims. "
                       "A result is only as strong as the provenance attached to its input "
                       "data.")));
    columns->addWidget(evidence, 2);
    root->addLayout(columns);

    auto* workflow = new SectionPanel(QStringLiteral("Assessment workflow"));
    auto* steps = new QHBoxLayout;
    steps->setSpacing(10);
    auto addStep = [&](const QString& number, const QString& title, const QString& text) {
        auto* card = new QFrame;
        card->setObjectName(QStringLiteral("panel"));
        auto* layout = new QVBoxLayout(card);
        layout->setContentsMargins(12, 10, 12, 12);
        layout->setSpacing(3);
        auto* badge = new QLabel(number);
        badge->setObjectName(QStringLiteral("badge"));
        badge->setProperty("badgeKind", QStringLiteral("analytical"));
        badge->setAlignment(Qt::AlignCenter);
        badge->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
        layout->addWidget(badge);
        auto* heading = new QLabel(title);
        heading->setObjectName(QStringLiteral("stepTitle"));
        layout->addWidget(heading);
        auto* body = new QLabel(text);
        body->setObjectName(QStringLiteral("pageSubtitle"));
        body->setWordWrap(true);
        layout->addWidget(body);
        layout->addStretch();
        steps->addWidget(card, 1);
    };
    addStep(QStringLiteral("1"), QStringLiteral("Import"),
            QStringLiteral("Load a sampled history or reversal sequence and map reference "
                           "distances."));
    addStep(QStringLiteral("2"), QStringLiteral("Configure"),
            QStringLiteral("Select extrapolation, rainflow convention, S-N parameters and "
                           "robustness intervals."));
    addStep(QStringLiteral("3"), QStringLiteral("Run"),
            QStringLiteral("Execute the deterministic pipeline with explicit validation."));
    addStep(QStringLiteral("4"), QStringLiteral("Review"),
            QStringLiteral("Inspect histories, rainflow bins, damage contributions and "
                           "sensitivity bounds."));
    addStep(QStringLiteral("5"), QStringLiteral("Report"),
            QStringLiteral("Generate an offline HTML dashboard with hashes and provenance."));
    workflow->body()->addLayout(steps);
    root->addWidget(workflow);

    auto* quick = new SectionPanel(QStringLiteral("Quick actions"));
    auto* quickButtons = new QHBoxLayout;
    quickButtons->setSpacing(8);
    auto* getStarted = primaryButton(QStringLiteral("Get started"));
    auto* importButton = new QPushButton(QStringLiteral("Import dataset"));
    auto* benchmarkButton = new QPushButton(QStringLiteral("Open benchmark centre"));
    auto* resultsButton = new QPushButton(QStringLiteral("View results"));
    quickButtons->addWidget(getStarted);
    quickButtons->addWidget(importButton);
    quickButtons->addWidget(benchmarkButton);
    quickButtons->addWidget(resultsButton);
    quickButtons->addStretch();
    quick->body()->addLayout(quickButtons);
    datasetStatus_ = new QLabel(QStringLiteral("No dataset loaded."));
    datasetStatus_->setObjectName(QStringLiteral("pageSubtitle"));
    datasetStatus_->setWordWrap(true);
    quick->body()->addWidget(datasetStatus_);
    root->addWidget(quick);

    root->addWidget(makeNote(
        QStringLiteral("Scientific guardrail: the software does not implement a general FEA "
                       "solver, weld-root assessment, effective notch stress, multiaxial "
                       "critical-plane analysis, proprietary FEA import or probabilistic "
                       "crack propagation."),
        QStringLiteral("noteWarn")));
    root->addStretch();

    connect(demo, &QPushButton::clicked, this, [this] {
        QApplication::setOverrideCursor(Qt::WaitCursor);
        QApplication::processEvents();
        QString error;
        const bool ok = model_->runClassroomDemo(&error);
        QApplication::restoreOverrideCursor();
        if (!ok) {
            QMessageBox::warning(this, QStringLiteral("Classroom demonstration"),
                                 error.isEmpty() ? QStringLiteral("Run failed.") : error);
            return;
        }
        emit navigateRequested(static_cast<int>(PageIndex::DemoResults));
        refresh();
    });
    connect(newButton, &QPushButton::clicked, this, [this] {
        emit navigateRequested(static_cast<int>(PageIndex::NewAssessment));
    });
    connect(importButton, &QPushButton::clicked, this, [this] {
        emit navigateRequested(static_cast<int>(PageIndex::ImportDataset));
    });
    connect(benchmarkButton, &QPushButton::clicked, this, [this] {
        emit navigateRequested(static_cast<int>(PageIndex::Benchmark));
    });
    connect(resultsButton, &QPushButton::clicked, this, [this] {
        emit navigateRequested(static_cast<int>(PageIndex::Results));
    });
    connect(getStarted, &QPushButton::clicked, this, [this] {
        emit navigateRequested(static_cast<int>(PageIndex::ImportDataset));
    });

    refresh();
}

void OverviewPage::refresh() {
    const auto report = model_->runVerification();
    verification_->setText(QStringLiteral("%1/%2").arg(report.passed).arg(
        report.passed + report.failed + report.notRun));
    if (model_->hasDataset()) {
        datasetStatus_->setText(
            QStringLiteral("Loaded dataset: %1 | %2 samples | SHA-256 %3...")
                .arg(QFileInfo(model_->datasetPath()).fileName())
                .arg(model_->dataset().sampleCount())
                .arg(model_->datasetSha256().left(16)));
    } else {
        datasetStatus_->setText(QStringLiteral(
            "No dataset loaded. Start with the bundled synthetic demonstration or import a "
            "CSV file."));
    }
}

// ---------------------------------------------------------------------------
// New Assessment
// ---------------------------------------------------------------------------
NewAssessmentPage::NewAssessmentPage(ProjectModel* model, QWidget* parent)
    : PageWidget(model, parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(30, 24, 30, 32);
    root->setSpacing(16);

    auto* header = new PageHeader(
        tr("New Assessment"),
        QStringLiteral("Define the project, data provenance, geometry and material before "
                       "importing a stress history."),
        this);
    header->setBadge(QStringLiteral("DRAFT"), QStringLiteral("info"));
    auto* save = new QPushButton(QStringLiteral("Save configuration..."), this);
    header->actions()->addWidget(save);
    root->addWidget(header);
    root->addWidget(makeWizardStepStrip(0));

    root->addWidget(makeNote(
        QStringLiteral("Provenance fields are mandatory because the report labels the evidence "
                       "type. Choose Synthetic, Analytical, CalculiX-derived or Experimental "
                       "honestly; the software does not verify the claim."),
        QStringLiteral("noteWarn")));

    auto* identity = new SectionPanel(QStringLiteral("Project identity"));
    auto* identityForm = makeForm();
    projectName_ = new QLineEdit;
    assessmentId_ = new QLineEdit;
    auto* idRow = new QWidget;
    auto* idLayout = new QHBoxLayout(idRow);
    idLayout->setContentsMargins(0, 0, 0, 0);
    idLayout->setSpacing(6);
    idLayout->addWidget(assessmentId_, 1);
    auto* suggest = new QPushButton(QStringLiteral("Suggest"));
    idLayout->addWidget(suggest);
    addFormRow(identityForm, QStringLiteral("Project name"), projectName_);
    addFormRow(identityForm, QStringLiteral("Assessment ID"), idRow,
               QStringLiteral("Used for output folders and audit records."));
    identity->body()->addLayout(identityForm);
    root->addWidget(identity);

    auto* provenance = new SectionPanel(QStringLiteral("Data provenance"),
                                        QStringLiteral("Recorded in every report and audit "
                                                       "record"));
    auto* provenanceForm = makeForm();
    origin_ = new QComboBox;
    origin_->addItem(QStringLiteral("Synthetic demonstration"), QStringLiteral("synthetic"));
    origin_->addItem(QStringLiteral("Analytical verification"), QStringLiteral("analytical"));
    origin_->addItem(QStringLiteral("CalculiX-derived FEA"), QStringLiteral("calculix_fea"));
    origin_->addItem(QStringLiteral("Independent benchmark"),
                     QStringLiteral("independent_benchmark"));
    origin_->addItem(QStringLiteral("Experimental data"), QStringLiteral("experimental"));
    solver_ = new QLineEdit;
    solverVersion_ = new QLineEdit;
    stressRecovery_ = new QLineEdit;
    gitSha_ = new QLineEdit;
    sourceDescription_ = new QPlainTextEdit;
    sourceDescription_->setMaximumHeight(90);
    createdUtc_ = new QLineEdit;
    addFormRow(provenanceForm, QStringLiteral("Data origin"), origin_,
               QStringLiteral("Drives the evidence badge in the report."));
    addFormRow(provenanceForm, QStringLiteral("Solver / source"), solver_);
    addFormRow(provenanceForm, QStringLiteral("Solver version"), solverVersion_);
    addFormRow(provenanceForm, QStringLiteral("Stress recovery"), stressRecovery_,
               QStringLiteral("For example: surface stress sampled at x/t = 0.4, 0.9, 1.0, "
                              "1.4."));
    addFormRow(provenanceForm, QStringLiteral("Git SHA / dataset tag"), gitSha_);
    addFormRow(provenanceForm, QStringLiteral("Source description"), sourceDescription_);
    addFormRow(provenanceForm, QStringLiteral("Created (UTC)"), createdUtc_);
    provenance->body()->addLayout(provenanceForm);
    root->addWidget(provenance);

    auto* geometry = new SectionPanel(QStringLiteral("Geometry and material"));
    auto* geometryForm = makeForm();
    thickness_ = new QDoubleSpinBox;
    thickness_->setRange(1.0, 500.0);
    thickness_->setDecimals(3);
    thickness_->setSuffix(QStringLiteral(" mm"));
    youngsModulus_ = new QDoubleSpinBox;
    youngsModulus_->setRange(1.0, 2000.0);
    youngsModulus_->setDecimals(2);
    youngsModulus_->setSuffix(QStringLiteral(" GPa"));
    poisson_ = new QDoubleSpinBox;
    poisson_->setRange(-0.99, 0.49);
    poisson_->setDecimals(3);
    poisson_->setSingleStep(0.01);
    materialDescription_ = new QLineEdit;
    auto* joint = new QLabel(QStringLiteral("IIW type a (welded plate)"));
    joint->setObjectName(QStringLiteral("note"));
    addFormRow(geometryForm, QStringLiteral("Plate thickness t"), thickness_);
    addFormRow(geometryForm, QStringLiteral("Hot-spot type"), joint,
               QStringLiteral("Only IIW type a is implemented."));
    addFormRow(geometryForm, QStringLiteral("Joint family"),
               new QLabel(QStringLiteral("welded_plate")));
    addFormRow(geometryForm, QStringLiteral("Young's modulus E"), youngsModulus_);
    addFormRow(geometryForm, QStringLiteral("Poisson's ratio"), poisson_);
    addFormRow(geometryForm, QStringLiteral("Material description"), materialDescription_);
    geometry->body()->addLayout(geometryForm);
    root->addWidget(geometry);

    auto* actions = makeButtonRow({primaryButton(QStringLiteral("Continue to dataset")),
                                   new QPushButton(QStringLiteral("Save configuration..."))});
    root->addWidget(actions);
    root->addStretch();

    connect(projectName_, &QLineEdit::editingFinished, this, [this] {
        if (updating_) return;
        model_->draft().project_name = projectName_->text().toStdString();
        model_->touchConfiguration();
    });
    connect(assessmentId_, &QLineEdit::editingFinished, this, [this] {
        if (updating_) return;
        model_->draft().assessment_id = assessmentId_->text().toStdString();
        model_->touchConfiguration();
    });
    connect(suggest, &QPushButton::clicked, this, [this] {
        assessmentId_->setText(QString::fromStdString(
            suggestedAssessmentId(projectName_->text().toStdString())));
    });
    connect(origin_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] {
        if (updating_) return;
        model_->draft().provenance.data_origin = origin_->currentData().toString().toStdString();
        model_->touchConfiguration();
    });
    connect(solver_, &QLineEdit::editingFinished, this, [this] {
        if (updating_) return;
        model_->draft().provenance.solver = solver_->text().toStdString();
        model_->touchConfiguration();
    });
    connect(solverVersion_, &QLineEdit::editingFinished, this, [this] {
        if (updating_) return;
        model_->draft().provenance.solver_version = solverVersion_->text().toStdString();
        model_->touchConfiguration();
    });
    connect(stressRecovery_, &QLineEdit::editingFinished, this, [this] {
        if (updating_) return;
        model_->draft().provenance.stress_recovery = stressRecovery_->text().toStdString();
        model_->touchConfiguration();
    });
    connect(gitSha_, &QLineEdit::editingFinished, this, [this] {
        if (updating_) return;
        model_->draft().provenance.git_sha = gitSha_->text().toStdString();
        model_->touchConfiguration();
    });
    connect(sourceDescription_, &QPlainTextEdit::textChanged, this, [this] {
        if (updating_) return;
        model_->draft().provenance.source_description =
            sourceDescription_->toPlainText().toStdString();
        model_->touchConfiguration();
    });
    connect(createdUtc_, &QLineEdit::editingFinished, this, [this] {
        if (updating_) return;
        model_->draft().provenance.created_utc = createdUtc_->text().toStdString();
        model_->touchConfiguration();
    });
    connect(thickness_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
            [this](double value) {
                if (updating_) return;
                model_->draft().geometry.plate_thickness_mm = value;
                model_->touchConfiguration();
            });
    connect(youngsModulus_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
            [this](double value) {
                if (updating_) return;
                model_->draft().material.youngs_modulus_gpa = value;
                model_->touchConfiguration();
            });
    connect(poisson_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
            [this](double value) {
                if (updating_) return;
                model_->draft().material.poisson_ratio = value;
                model_->touchConfiguration();
            });
    connect(materialDescription_, &QLineEdit::editingFinished, this, [this] {
        if (updating_) return;
        model_->draft().material.description = materialDescription_->text().toStdString();
        model_->touchConfiguration();
    });
    connect(save, &QPushButton::clicked, this, [this] { saveConfiguration(); });
    connect(actions->findChildren<QPushButton*>().at(1), &QPushButton::clicked, this,
            [this] { saveConfiguration(); });
    connect(actions->findChildren<QPushButton*>().at(0), &QPushButton::clicked, this, [this] {
        emit navigateRequested(static_cast<int>(PageIndex::ImportDataset));
    });

    refresh();
}

void NewAssessmentPage::refresh() {
    updating_ = true;
    projectName_->setText(QString::fromStdString(model_->draft().project_name));
    assessmentId_->setText(QString::fromStdString(model_->draft().assessment_id));
    const QString origin = QString::fromStdString(model_->draft().provenance.data_origin);
    const int originIndex = origin_->findData(origin);
    origin_->setCurrentIndex(originIndex >= 0 ? originIndex : 0);
    solver_->setText(QString::fromStdString(model_->draft().provenance.solver));
    solverVersion_->setText(QString::fromStdString(model_->draft().provenance.solver_version));
    stressRecovery_->setText(
        QString::fromStdString(model_->draft().provenance.stress_recovery));
    gitSha_->setText(QString::fromStdString(model_->draft().provenance.git_sha));
    sourceDescription_->setPlainText(
        QString::fromStdString(model_->draft().provenance.source_description));
    createdUtc_->setText(QString::fromStdString(model_->draft().provenance.created_utc));
    thickness_->setValue(model_->draft().geometry.plate_thickness_mm);
    youngsModulus_->setValue(model_->draft().material.youngs_modulus_gpa);
    poisson_->setValue(model_->draft().material.poisson_ratio);
    materialDescription_->setText(
        QString::fromStdString(model_->draft().material.description));
    updating_ = false;
}

void NewAssessmentPage::saveConfiguration() {
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Save assessment configuration"),
        QDir(model_->defaultReportDirectory()).filePath(QStringLiteral("assessment.json")),
        QStringLiteral("JSON configuration (*.json)"));
    if (path.isEmpty()) return;
    QString error;
    if (!model_->saveProject(path, &error)) {
        QMessageBox::warning(this, QStringLiteral("Save configuration"), error);
    }
}

// ---------------------------------------------------------------------------
// Import Dataset
// ---------------------------------------------------------------------------
ImportDatasetPage::ImportDatasetPage(ProjectModel* model, QWidget* parent)
    : PageWidget(model, parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(30, 24, 30, 32);
    root->setSpacing(16);

    auto* header = new PageHeader(
        QStringLiteral("Import Dataset"),
        QStringLiteral("Load a CSV stress history, inspect the preview and map columns to "
                       "IIW reference distances."),
        this);
    header->setBadge(QStringLiteral("CSV"), QStringLiteral("info"));
    root->addWidget(header);

    auto* filePanel = new SectionPanel(QStringLiteral("Dataset file"));
    path_ = new QLineEdit;
    path_->setPlaceholderText(QStringLiteral("Absolute path or use Browse..."));
    auto* browseButton = new QPushButton(QStringLiteral("Browse..."));
    loadButton_ = primaryButton(QStringLiteral("Load and validate"));
    auto* fileRow = new QHBoxLayout;
    fileRow->setSpacing(8);
    fileRow->addWidget(path_, 1);
    fileRow->addWidget(browseButton);
    fileRow->addWidget(loadButton_);
    filePanel->body()->addLayout(fileRow);
    filePanel->body()->addWidget(makeNote(
        QStringLiteral("Expected format: one time column in seconds and stress columns in MPa. "
                       "Sample values must be finite and timestamps strictly increasing. "
                       "Reversal sequences are accepted when the representation is set "
                       "accordingly.")));
    root->addWidget(filePanel);

    auto* previewPanel = new SectionPanel(QStringLiteral("Dataset preview"));
    summary_ = new QLabel(QStringLiteral("No dataset loaded."));
    summary_->setObjectName(QStringLiteral("pageSubtitle"));
    summary_->setWordWrap(true);
    sha_ = new QLabel;
    sha_->setObjectName(QStringLiteral("pageSubtitle"));
    sha_->setWordWrap(true);
    sha_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    previewTable_ = new QTableWidget;
    previewTable_->setMinimumHeight(230);
    previewTable_->setMaximumHeight(330);
    previewPanel->body()->addWidget(summary_);
    previewPanel->body()->addWidget(sha_);
    previewPanel->body()->addWidget(previewTable_);
    root->addWidget(previewPanel);

    auto* mappingPanel = new SectionPanel(
        QStringLiteral("Column mapping"),
        QStringLiteral("The selected method determines which reference distances are "
                       "mandatory."));
    auto* topRow = new QHBoxLayout;
    topRow->setSpacing(12);
    auto* timeLabel = new QLabel(QStringLiteral("Time column"));
    timeColumn_ = new QComboBox;
    auto* representationLabel = new QLabel(QStringLiteral("Representation"));
    representation_ = new QComboBox;
    representation_->addItem(QStringLiteral("Sampled history"), QStringLiteral("sampled"));
    representation_->addItem(QStringLiteral("Reversal sequence"), QStringLiteral("reversals"));
    auto* autoMap = new QPushButton(QStringLiteral("Auto-map"));
    topRow->addWidget(timeLabel);
    topRow->addWidget(timeColumn_);
    topRow->addSpacing(12);
    topRow->addWidget(representationLabel);
    topRow->addWidget(representation_);
    topRow->addStretch();
    topRow->addWidget(autoMap);
    mappingPanel->body()->addLayout(topRow);

    auto* grid = new QGridLayout;
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(8);
    for (int i = 0; i < 4; ++i) {
        auto* label = new QLabel(ratioText(kRatios[i]));
        mapping_[i] = new QComboBox;
        grid->addWidget(label, i / 2, (i % 2) * 2);
        grid->addWidget(mapping_[i], i / 2, (i % 2) * 2 + 1);
    }
    mappingPanel->body()->addLayout(grid);
    mappingStatus_ = new QLabel;
    mappingStatus_->setObjectName(QStringLiteral("note"));
    mappingStatus_->setWordWrap(true);
    mappingPanel->body()->addWidget(mappingStatus_);
    root->addWidget(mappingPanel);

    auto* actions = makeButtonRow(
        {new QPushButton(QStringLiteral("Use bundled demonstration")),
         new QPushButton(QStringLiteral("Apply mapping")),
         primaryButton(QStringLiteral("Continue to configuration"))});
    root->addWidget(actions);
    root->addStretch();

    connect(browseButton, &QPushButton::clicked, this, [this] { browse(); });
    connect(loadButton_, &QPushButton::clicked, this, [this] { loadFile(); });
    connect(autoMap, &QPushButton::clicked, this, [this] {
        model_->autoMapColumns();
        QString error;
        if (!model_->rebuildDataset(&error)) {
            setNoteStyle(mappingStatus_, error, QStringLiteral("noteWarn"));
        } else {
            setNoteStyle(mappingStatus_,
                         QStringLiteral("Columns auto-mapped and dataset rebuilt."),
                         QStringLiteral("noteOk"));
        }
        refresh();
    });
    connect(actions->findChildren<QPushButton*>().at(0), &QPushButton::clicked, this, [this] {
        QString error;
        if (!model_->loadBundledDemo(&error)) {
            QMessageBox::warning(this, QStringLiteral("Demonstration"), error);
        }
        refresh();
    });
    connect(actions->findChildren<QPushButton*>().at(1), &QPushButton::clicked, this,
            [this] { applyMapping(); });
    connect(actions->findChildren<QPushButton*>().at(2), &QPushButton::clicked, this, [this] {
        emit navigateRequested(static_cast<int>(PageIndex::Configuration));
    });

    refresh();
}

void ImportDatasetPage::browse() {
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Open stress-history CSV"), QDir::currentPath(),
        QStringLiteral("CSV files (*.csv *.txt);;All files (*.*)"));
    if (!path.isEmpty()) path_->setText(path);
}

void ImportDatasetPage::loadFile() {
    QString error;
    const bool ok = model_->loadDataset(path_->text(), &error);
    refresh();
    if (!ok) {
        setNoteStyle(mappingStatus_, error, QStringLiteral("noteWarn"));
        QMessageBox::warning(this, QStringLiteral("Dataset"), error);
    } else {
        setNoteStyle(mappingStatus_, QStringLiteral("Dataset loaded and validated."),
                     QStringLiteral("noteOk"));
    }
}

void ImportDatasetPage::applyMapping() {
    if (!model_->hasDataset() && model_->preview().headers.empty()) {
        setNoteStyle(mappingStatus_, QStringLiteral("Load a dataset file first."),
                     QStringLiteral("noteWarn"));
        return;
    }
    model_->draft().stress_history.time_column = timeColumn_->currentData().toString().toStdString();
    model_->draft().stress_history.representation =
        representation_->currentData().toString() == QStringLiteral("reversals")
            ? HotSpotRepresentation::Reversals
            : HotSpotRepresentation::Sampled;
    for (int i = 0; i < 4; ++i) {
        const QString column = mapping_[i]->currentData().toString();
        model_->setColumnMapping(kRatios[i], column);
    }
    QString error;
    const bool ok = model_->rebuildDataset(&error);
    refresh();
    if (!ok) {
        setNoteStyle(mappingStatus_, error, QStringLiteral("noteWarn"));
    } else {
        setNoteStyle(mappingStatus_,
                     QStringLiteral("Mapping applied; dataset rebuilt with %1 samples.")
                         .arg(model_->dataset().sampleCount()),
                     QStringLiteral("noteOk"));
    }
}

void ImportDatasetPage::populateMappingCombos() {
    const QStringList headers = model_->headers();
    const QSignalBlocker blockTime(timeColumn_);
    timeColumn_->clear();
    for (const auto& header : headers) timeColumn_->addItem(header, header);
    const QString currentTime =
        QString::fromStdString(model_->draft().stress_history.time_column);
    const int timeIndex = timeColumn_->findData(currentTime);
    if (timeIndex >= 0) timeColumn_->setCurrentIndex(timeIndex);

    const QSignalBlocker blockRepresentation(representation_);
    const QString representation =
        toString(model_->draft().stress_history.representation) == "reversals"
            ? QStringLiteral("reversals")
            : QStringLiteral("sampled");
    const int representationIndex = representation_->findData(representation);
    if (representationIndex >= 0) representation_->setCurrentIndex(representationIndex);

    for (int i = 0; i < 4; ++i) {
        const QSignalBlocker blocker(mapping_[i]);
        mapping_[i]->clear();
        mapping_[i]->addItem(QStringLiteral("(not mapped)"), QString());
        for (const auto& header : headers) mapping_[i]->addItem(header, header);
        const QString current = model_->mappedColumn(kRatios[i]);
        const int index = mapping_[i]->findData(current);
        mapping_[i]->setCurrentIndex(index >= 0 ? index : 0);
    }
}

void ImportDatasetPage::refreshPreview() {
    const auto& preview = model_->preview();
    QStringList headers;
    for (const auto& header : preview.headers) headers << QString::fromStdString(header);
    setupTable(previewTable_, headers);
    const int limit = std::min<int>(200, static_cast<int>(preview.rows.size()));
    for (int row = 0; row < limit; ++row) {
        QStringList values;
        for (const auto& value : preview.rows[static_cast<std::size_t>(row)]) {
            values << QString::fromStdString(value);
        }
        appendTableRow(previewTable_, values);
    }
    fitTableRows(previewTable_);
}

void ImportDatasetPage::refreshSummary() {
    const auto& preview = model_->preview();
    if (preview.headers.empty()) {
        summary_->setText(QStringLiteral("No dataset loaded."));
        sha_->clear();
        return;
    }
    const auto& draft = model_->draft();
    QString text = QStringLiteral("%1 rows | %2 columns | time column: %3 | representation: %4")
                       .arg(preview.rows.size())
                       .arg(preview.headers.size())
                       .arg(QString::fromStdString(draft.stress_history.time_column))
                       .arg(QString::fromStdString(
                           toString(draft.stress_history.representation)));
    if (preview.rows.size() > 200) {
        text += QStringLiteral(" | preview limited to the first 200 rows");
    }
    summary_->setText(text);
    sha_->setText(QStringLiteral("Dataset SHA-256: %1").arg(model_->datasetSha256()));
}

void ImportDatasetPage::refresh() {
    updating_ = true;
    path_->setText(model_->datasetPath());
    populateMappingCombos();
    refreshPreview();
    refreshSummary();
    updating_ = false;
}

// ---------------------------------------------------------------------------
// Assessment Configuration
// ---------------------------------------------------------------------------
ConfigurationPage::ConfigurationPage(ProjectModel* model, QWidget* parent)
    : PageWidget(model, parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(30, 24, 30, 32);
    root->setSpacing(16);

    auto* header = new PageHeader(
        QStringLiteral("Assessment Configuration"),
        QStringLiteral("Select the extrapolation and S-N conventions, then define the "
                       "deterministic reference-distance sweep."),
        this);
    header->setBadge(QStringLiteral("EXACT IIW WEIGHTS"), QStringLiteral("analytical"));
    auto* run = primaryButton(QStringLiteral("Run assessment"), this);
    header->actions()->addWidget(run);
    root->addWidget(header);

    root->addWidget(makeNote(
        QStringLiteral("Reference distances for the nominal run are fixed by the selected IIW "
                       "method. User-supplied extrapolation weights are rejected by the "
                       "configuration parser; weights are always recomputed from the "
                       "distances.")));

    auto* extrapolation = new SectionPanel(QStringLiteral("Extrapolation and rainflow"));
    auto* form = makeForm();
    method_ = new QComboBox;
    method_->addItem(QStringLiteral("Linear / quadratic comparison"), QStringLiteral("comparison"));
    method_->addItem(QStringLiteral("IIW linear (0.4, 1.0)"), QStringLiteral("linear_iiw"));
    method_->addItem(QStringLiteral("IIW quadratic (0.4, 0.9, 1.4)"),
                     QStringLiteral("quadratic_iiw"));
    ratios_ = new QLabel;
    ratios_->setObjectName(QStringLiteral("pageSubtitle"));
    rainflow_ = new QComboBox;
    rainflow_->addItem(QStringLiteral("Thesis four-point (primary convention)"),
                       QStringLiteral("thesis_four_point"));
    rainflow_->addItem(QStringLiteral("Consecutive half-cycles (secondary convention)"),
                       QStringLiteral("consecutive_half_cycles"));
    addFormRow(form, QStringLiteral("Method"), method_);
    addFormRow(form, QStringLiteral("Nominal reference distances"), ratios_);
    addFormRow(form, QStringLiteral("Rainflow convention"), rainflow_,
               QStringLiteral("The thesis four-point implementation is the primary "
                              "convention. ASTM E1049 / Amzallag are not claimed."));
    extrapolation->body()->addLayout(form);
    root->addWidget(extrapolation);

    auto* sn = new SectionPanel(QStringLiteral("S-N curve"));
    auto* snForm = makeForm();
    fatigueClass_ = new QDoubleSpinBox;
    fatigueClass_->setRange(1.0, 2000.0);
    fatigueClass_->setDecimals(3);
    fatigueClass_->setSuffix(QStringLiteral(" MPa"));
    m1_ = new QDoubleSpinBox;
    m1_->setRange(1.01, 20.0);
    m1_->setDecimals(3);
    m1_->setSingleStep(0.5);
    m2_ = new QDoubleSpinBox;
    m2_->setRange(1.01, 30.0);
    m2_->setDecimals(3);
    m2_->setSingleStep(0.5);
    nC_ = new QDoubleSpinBox;
    nC_->setRange(1.0e3, 1.0e12);
    nC_->setDecimals(0);
    nC_->setSingleStep(1.0e6);
    nKnee_ = new QDoubleSpinBox;
    nKnee_->setRange(1.0e3, 1.0e12);
    nKnee_->setDecimals(0);
    nKnee_->setSingleStep(1.0e6);
    nCut_ = new QDoubleSpinBox;
    nCut_->setRange(1.0e3, 1.0e12);
    nCut_->setDecimals(0);
    nCut_->setSingleStep(1.0e6);
    convention_ = new QComboBox;
    convention_->addItem(QStringLiteral("Variable amplitude (VA)"), QStringLiteral("VA"));
    convention_->addItem(QStringLiteral("Constant amplitude (CA)"), QStringLiteral("CA"));
    addFormRow(snForm, QStringLiteral("Fatigue class FAT"), fatigueClass_,
               QStringLiteral("IIW fatigue class for the welded detail category. "
                              "Defines the S-N curve position."));
    addFormRow(snForm, QStringLiteral("Primary slope m1"), m1_,
               QStringLiteral("Primary S-N slope (constant-amplitude branch). "
                              "IIW default: 3.0."));
    addFormRow(snForm, QStringLiteral("Secondary slope m2"), m2_,
               QStringLiteral("Secondary S-N slope (variable-amplitude branch). "
                              "IIW default: 5.0."));
    addFormRow(snForm, QStringLiteral("Reference cycles N_C"), nC_,
               QStringLiteral("Reference cycle count at the knee point. "
                              "IIW default: 5,000,000."));
    addFormRow(snForm, QStringLiteral("Knee cycles N_knee"), nKnee_,
               QStringLiteral("Knee point where slope transitions from m1 to m2. "
                              "IIW default: 5,000,000 cycles."));
    addFormRow(snForm, QStringLiteral("Cut-off cycles N_cut"), nCut_,
               QStringLiteral("Cut-off cycle count below which damage is not accumulated. "
                              "IIW default: 100,000,000 cycles."));
    addFormRow(snForm, QStringLiteral("Fatigue convention"), convention_,
               QStringLiteral("CA applies the primary branch with the constant-amplitude "
                              "fatigue limit; VA uses the secondary branch down to the "
                              "cut-off stress."));
    sn->body()->addLayout(snForm);
    root->addWidget(sn);

    auto* thickness = new SectionPanel(QStringLiteral("Thickness correction"));
    auto* thicknessForm = makeForm();
    tRef_ = new QDoubleSpinBox;
    tRef_->setRange(1.0, 500.0);
    tRef_->setDecimals(3);
    tRef_->setSuffix(QStringLiteral(" mm"));
    nt_ = new QDoubleSpinBox;
    nt_->setRange(0.0, 1.0);
    nt_->setDecimals(3);
    nt_->setSingleStep(0.05);
    addFormRow(thicknessForm, QStringLiteral("Reference thickness t_ref"), tRef_);
    addFormRow(thicknessForm, QStringLiteral("Exponent n_t"), nt_,
               QStringLiteral("Correction is applied only when the plate thickness exceeds "
                              "t_ref; at or below t_ref the factor is exactly 1."));
    thickness->body()->addLayout(thicknessForm);
    root->addWidget(thickness);

    auto* robustness = new SectionPanel(
        QStringLiteral("Reference-distance sensitivity"),
        QStringLiteral("Deterministic sweep, not probabilistic uncertainty propagation"));
    auto* robustnessTop = new QHBoxLayout;
    robustnessTop->setSpacing(14);
    robustnessEnabled_ = new QCheckBox(QStringLiteral("Enable sweep"));
    samplesPerAxis_ = new QSpinBox;
    samplesPerAxis_->setRange(1, 21);
    auto* reset = new QPushButton(QStringLiteral("Reset intervals"));
    robustnessTop->addWidget(robustnessEnabled_);
    robustnessTop->addSpacing(10);
    robustnessTop->addWidget(new QLabel(QStringLiteral("Samples per axis")));
    robustnessTop->addWidget(samplesPerAxis_);
    robustnessTop->addStretch();
    robustnessTop->addWidget(reset);
    robustness->body()->addLayout(robustnessTop);

    intervals_ = new QTableWidget;
    setupTable(intervals_, {QStringLiteral("Reference x/t"), QStringLiteral("Nominal"),
                            QStringLiteral("Lower"), QStringLiteral("Upper"),
                            QStringLiteral("Enabled")});
    intervals_->setEditTriggers(QAbstractItemView::DoubleClicked |
                                QAbstractItemView::EditKeyPressed |
                                QAbstractItemView::AnyKeyPressed);
    intervals_->setMinimumHeight(170);
    intervals_->setMaximumHeight(230);
    robustness->body()->addWidget(intervals_);
    robustness->body()->addWidget(makeNote(
        QStringLiteral("Intervals are swept inside the sampled reference-distance range. The "
                       "resulting damage bounds are deterministic sensitivity evidence, not a "
                       "rigorous probability interval and not a physical uncertainty claim."),
        QStringLiteral("noteWarn")));
    root->addWidget(robustness);

    validation_ = new QLabel;
    validation_->setWordWrap(true);
    validation_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    root->addWidget(validation_);

    auto* save = new QPushButton(QStringLiteral("Save configuration..."));
    auto* validate = new QPushButton(QStringLiteral("Refresh validation"));
    auto* continueRun = primaryButton(QStringLiteral("Continue to run"));
    root->addWidget(makeButtonRow({validate, save, continueRun}));
    root->addStretch();

    connect(method_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) { methodChanged(); });
    connect(rainflow_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        if (updating_) return;
        model_->draft().extrapolation.rainflow_convention =
            rainflow_->currentData().toString().toStdString();
        model_->touchConfiguration();
        updateValidation();
    });
    connect(fatigueClass_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
            [this](double value) {
                if (updating_) return;
                model_->draft().sn.fatigue_class_mpa = value;
                model_->touchConfiguration();
                updateValidation();
            });
    connect(m1_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double value) {
        if (updating_) return;
        model_->draft().sn.m1 = value;
        model_->touchConfiguration();
        updateValidation();
    });
    connect(m2_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double value) {
        if (updating_) return;
        model_->draft().sn.m2 = value;
        model_->touchConfiguration();
        updateValidation();
    });
    connect(nC_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double value) {
        if (updating_) return;
        model_->draft().sn.n_c = value;
        model_->touchConfiguration();
        updateValidation();
    });
    connect(nKnee_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
            [this](double value) {
                if (updating_) return;
                model_->draft().sn.n_knee = value;
                model_->touchConfiguration();
                updateValidation();
            });
    connect(nCut_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
            [this](double value) {
                if (updating_) return;
                model_->draft().sn.n_cut = value;
                model_->touchConfiguration();
                updateValidation();
            });
    connect(convention_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        if (updating_) return;
        model_->draft().sn.convention =
            convention_->currentData().toString() == QStringLiteral("CA")
                ? FatigueConvention::ConstantAmplitude
                : FatigueConvention::VariableAmplitude;
        model_->touchConfiguration();
        updateValidation();
    });
    connect(tRef_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
            [this](double value) {
                if (updating_) return;
                model_->draft().thickness_correction.t_ref_mm = value;
                model_->touchConfiguration();
                updateValidation();
            });
    connect(nt_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double value) {
        if (updating_) return;
        model_->draft().thickness_correction.n_t = value;
        model_->touchConfiguration();
        updateValidation();
    });
    connect(robustnessEnabled_, &QCheckBox::toggled, this, [this](bool checked) {
        if (updating_) return;
        model_->draft().robustness.enabled = checked;
        model_->touchConfiguration();
        updateValidation();
    });
    connect(samplesPerAxis_, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int value) {
        if (updating_) return;
        model_->draft().robustness.samples_per_axis = value;
        model_->touchConfiguration();
        updateValidation();
    });
    connect(intervals_, &QTableWidget::cellChanged, this, [this](int, int) {
        readIntervalTable();
    });
    connect(reset, &QPushButton::clicked, this, [this] { resetIntervals(); });
    connect(validate, &QPushButton::clicked, this, [this] { updateValidation(); });
    connect(save, &QPushButton::clicked, this, [this] { saveConfiguration(); });
    connect(run, &QPushButton::clicked, this, [this] {
        emit navigateRequested(static_cast<int>(PageIndex::RunAssessment));
    });
    connect(continueRun, &QPushButton::clicked, this, [this] {
        emit navigateRequested(static_cast<int>(PageIndex::RunAssessment));
    });

    refresh();
}

void ConfigurationPage::refresh() {
    updating_ = true;
    const auto& draft = model_->draft();
    const int methodIndex = method_->findData(
        QString::fromStdString(draft.extrapolation.method));
    method_->setCurrentIndex(methodIndex >= 0 ? methodIndex : 0);
    ratios_->setText(ratioListText(draft.extrapolation.reference_distances_ratio));
    const int rainflowIndex = rainflow_->findData(
        QString::fromStdString(draft.extrapolation.rainflow_convention));
    rainflow_->setCurrentIndex(rainflowIndex >= 0 ? rainflowIndex : 0);
    fatigueClass_->setValue(draft.sn.fatigue_class_mpa);
    m1_->setValue(draft.sn.m1);
    m2_->setValue(draft.sn.m2);
    nC_->setValue(draft.sn.n_c);
    nKnee_->setValue(draft.sn.n_knee);
    nCut_->setValue(draft.sn.n_cut);
    const int conventionIndex = convention_->findData(
        QString::fromStdString(toString(draft.sn.convention)));
    convention_->setCurrentIndex(conventionIndex >= 0 ? conventionIndex : 0);
    tRef_->setValue(draft.thickness_correction.t_ref_mm);
    nt_->setValue(draft.thickness_correction.n_t);
    robustnessEnabled_->setChecked(draft.robustness.enabled);
    samplesPerAxis_->setValue(draft.robustness.samples_per_axis);
    updateIntervalTable();
    updating_ = false;
    updateValidation();
}

void ConfigurationPage::applyMethodRatios() {
    const std::string method = model_->draft().extrapolation.method;
    std::vector<double> ratios;
    if (method == "linear_iiw") {
        ratios = {0.4, 1.0};
    } else if (method == "quadratic_iiw") {
        ratios = {0.4, 0.9, 1.4};
    } else {
        ratios = {0.4, 0.9, 1.0, 1.4};
    }
    model_->draft().extrapolation.reference_distances_ratio = ratios;
    ratios_->setText(ratioListText(ratios));
    for (double ratio : ratios) {
        if (model_->draft().intervalFor(ratio) == nullptr) {
            const double width = ratio == 1.0 ? 0.10 : 0.05;
            model_->draft().robustness.intervals.push_back(
                DistanceInterval{ratio, std::max(0.01, ratio - width), ratio + width, true});
        }
    }
    updateIntervalTable();
}

void ConfigurationPage::methodChanged() {
    if (updating_) return;
    model_->draft().extrapolation.method = method_->currentData().toString().toStdString();
    applyMethodRatios();
    model_->touchConfiguration();
    updateValidation();
}

void ConfigurationPage::updateIntervalTable() {
    if (intervals_ == nullptr) return;
    const QSignalBlocker blocker(intervals_);
    auto& values = model_->draft().robustness.intervals;
    std::sort(values.begin(), values.end(), [](const DistanceInterval& a,
                                               const DistanceInterval& b) {
        return a.nominal < b.nominal;
    });
    setupTable(intervals_, {QStringLiteral("Reference x/t"), QStringLiteral("Nominal"),
                            QStringLiteral("Lower"), QStringLiteral("Upper"),
                            QStringLiteral("Enabled")});
    intervals_->setRowCount(static_cast<int>(values.size()));
    intervals_->setEditTriggers(QAbstractItemView::DoubleClicked |
                                QAbstractItemView::EditKeyPressed |
                                QAbstractItemView::AnyKeyPressed);
    for (int row = 0; row < static_cast<int>(values.size()); ++row) {
        const auto& interval = values[static_cast<std::size_t>(row)];
        auto* ratio = new QTableWidgetItem(QString::number(interval.nominal, 'g', 6));
        ratio->setFlags(ratio->flags() & ~Qt::ItemIsEditable);
        auto* nominal = new QTableWidgetItem(QString::number(interval.nominal, 'g', 6));
        nominal->setFlags(nominal->flags() & ~Qt::ItemIsEditable);
        auto* lower = new QTableWidgetItem(QString::number(interval.lower, 'g', 6));
        auto* upper = new QTableWidgetItem(QString::number(interval.upper, 'g', 6));
        auto* enabled = new QTableWidgetItem;
        enabled->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        enabled->setCheckState(interval.enabled ? Qt::Checked : Qt::Unchecked);
        intervals_->setItem(row, 0, ratio);
        intervals_->setItem(row, 1, nominal);
        intervals_->setItem(row, 2, lower);
        intervals_->setItem(row, 3, upper);
        intervals_->setItem(row, 4, enabled);
    }
    fitTableRows(intervals_);
}

void ConfigurationPage::readIntervalTable() {
    if (updating_) return;
    std::vector<DistanceInterval> values;
    for (int row = 0; row < intervals_->rowCount(); ++row) {
        auto* lowerItem = intervals_->item(row, 2);
        auto* upperItem = intervals_->item(row, 3);
        auto* enabledItem = intervals_->item(row, 4);
        auto* nominalItem = intervals_->item(row, 1);
        if (lowerItem == nullptr || upperItem == nullptr || nominalItem == nullptr) continue;
        bool lowerOk = false;
        bool upperOk = false;
        bool nominalOk = false;
        const double lower = lowerItem->text().toDouble(&lowerOk);
        const double upper = upperItem->text().toDouble(&upperOk);
        const double nominal = nominalItem->text().toDouble(&nominalOk);
        if (!lowerOk || !upperOk || !nominalOk) continue;
        DistanceInterval interval;
        interval.nominal = nominal;
        interval.lower = lower;
        interval.upper = upper;
        interval.enabled = enabledItem != nullptr && enabledItem->checkState() == Qt::Checked;
        values.push_back(interval);
    }
    model_->draft().robustness.intervals = std::move(values);
    model_->touchConfiguration();
    updateValidation();
}

void ConfigurationPage::resetIntervals() {
    model_->draft().robustness.intervals.clear();
    applyMethodRatios();
    model_->touchConfiguration();
    updateValidation();
}

void ConfigurationPage::updateValidation() {
    if (validation_ == nullptr) return;
    auto valid = validateConfiguration(model_->draft(), availableColumns(*model_));
    if (valid) {
        setNoteStyle(validation_,
                     QStringLiteral("Validation passed. The configuration is consistent with "
                                    "the current dataset mappings and S-N invariants."),
                     QStringLiteral("noteOk"));
    } else {
        setNoteStyle(validation_,
                     QStringLiteral("Validation: %1")
                         .arg(QString::fromStdString(valid.error().toString())),
                     QStringLiteral("noteWarn"));
    }
}

void ConfigurationPage::saveConfiguration() {
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Save assessment configuration"),
        QDir(model_->defaultReportDirectory()).filePath(QStringLiteral("assessment.json")),
        QStringLiteral("JSON configuration (*.json)"));
    if (path.isEmpty()) return;
    QString error;
    if (!model_->saveProject(path, &error)) {
        QMessageBox::warning(this, QStringLiteral("Save configuration"), error);
    }
}

// ---------------------------------------------------------------------------
// Run Assessment
// ---------------------------------------------------------------------------
RunAssessmentPage::RunAssessmentPage(ProjectModel* model, QWidget* parent)
    : PageWidget(model, parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(30, 24, 30, 32);
    root->setSpacing(16);

    auto* header = new PageHeader(
        QStringLiteral("Run Assessment"),
        QStringLiteral("Execute the deterministic hot-spot, rainflow, S-N and damage pipeline "
                       "against the mapped dataset."),
        this);
    header->setBadge(QStringLiteral("DETERMINISTIC"), QStringLiteral("analytical"));
    runButton_ = primaryButton(QStringLiteral("Run assessment"), this);
    header->actions()->addWidget(runButton_);
    root->addWidget(header);

    toastHost_ = makeToastHost(this);
    root->addWidget(toastHost_);

    readiness_ = makeNote(QStringLiteral("Import a dataset before running the assessment."));
    root->addWidget(readiness_);

    auto* execution = new SectionPanel(
        QStringLiteral("Execution"),
        QStringLiteral("Configuration validation, computation and diagnostics"));
    status_ = new QLabel(QStringLiteral("No assessment has been run in this session."));
    status_->setWordWrap(true);
    status_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    execution->body()->addWidget(status_);
    resultSummary_ = new QLabel;
    resultSummary_->setWordWrap(true);
    resultSummary_->setTextFormat(Qt::PlainText);
    resultSummary_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    execution->body()->addWidget(resultSummary_);
    log_ = new QPlainTextEdit;
    log_->setReadOnly(true);
    log_->setMaximumBlockCount(2000);
    log_->setMinimumHeight(190);
    log_->setPlaceholderText(QStringLiteral("Execution log appears here."));
    execution->body()->addWidget(log_);

    auto* progress = new QProgressBar;
    progress->setRange(0, 0);
    progress->setValue(0);
    progress->setVisible(false);
    progress->setObjectName(QStringLiteral("runProgress"));
    execution->body()->addWidget(progress);
    root->addWidget(execution);

    auto* report = new SectionPanel(
        QStringLiteral("Offline report"),
        QStringLiteral("Standalone HTML dashboard with vendored Plotly.js, SHA-256 audit "
                       "records and CSV exports"));
    auto* directoryRow = new QHBoxLayout;
    directoryRow->setSpacing(8);
    reportDirectory_ = new QLineEdit;
    directoryRow->addWidget(reportDirectory_, 1);
    auto* browse = new QPushButton(QStringLiteral("Browse..."));
    directoryRow->addWidget(browse);
    report->body()->addLayout(directoryRow);
    generateButton_ = primaryButton(QStringLiteral("Generate report"));
    openReportButton_ = new QPushButton(QStringLiteral("Open report"));
    report->body()->addWidget(makeButtonRow({generateButton_, openReportButton_}));
    reportStatus_ = new QLabel;
    reportStatus_->setWordWrap(true);
    reportStatus_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    report->body()->addWidget(reportStatus_);
    root->addWidget(report);

    root->addWidget(makeNote(
        QStringLiteral("The run is fully deterministic for a fixed configuration, dataset and "
                       "build. Re-running identical inputs reproduces the same hot-spot "
                       "histories and damage; the volatile audit record only adds clock and "
                       "host information.")));
    root->addStretch();

    connect(runButton_, &QPushButton::clicked, this, [this] { runAssessment(); });
    connect(browse, &QPushButton::clicked, this, [this] { browseReportDirectory(); });
    connect(generateButton_, &QPushButton::clicked, this, [this] { generateReport(); });
    connect(openReportButton_, &QPushButton::clicked, this, [this] {
        const QString html = model_->lastReportHtml();
        if (!html.isEmpty()) QDesktopServices::openUrl(QUrl::fromLocalFile(html));
    });
    connect(model_, &ProjectModel::statusMessage, this,
            [this](const QString& message) { appendLog(message); });
    connect(model_, &ProjectModel::errorOccurred, this,
            [this](const QString& title, const QString& message) {
                appendLog(title + QStringLiteral(": ") + message);
            });
    connect(model_, &ProjectModel::runCompleted, this, [this] { refresh(); });
    connect(model_, &ProjectModel::datasetChanged, this, [this] { refresh(); });
    connect(model_, &ProjectModel::configurationChanged, this, [this] { refresh(); });

    refresh();
}

void RunAssessmentPage::refresh() {
    const bool datasetReady = !model_->preview().headers.empty();
    runButton_->setEnabled(datasetReady);
    if (!datasetReady) {
        setNoteStyle(readiness_,
                     QStringLiteral("Import a dataset before running the assessment."),
                     QStringLiteral("noteWarn"));
    } else {
        auto valid = validateConfiguration(model_->draft(), availableColumns(*model_));
        if (valid) {
            setNoteStyle(
                readiness_,
                QStringLiteral("Ready: %1 samples, %2 mapped reference distances, method '%3'.")
                    .arg(static_cast<qlonglong>(model_->preview().rows.size()))
                    .arg(static_cast<int>(model_->draft().stress_history.columns.size()))
                    .arg(methodName(model_->draft().extrapolation.method)),
                QStringLiteral("noteOk"));
        } else {
            setNoteStyle(readiness_,
                         QStringLiteral("Not ready: %1")
                             .arg(QString::fromStdString(valid.error().toString())),
                         QStringLiteral("noteWarn"));
        }
    }

    if (reportDirectory_->text().trimmed().isEmpty()) {
        reportDirectory_->setText(model_->defaultReportDirectory());
    }

    const auto* result = model_->result();
    if (result != nullptr) {
        QStringList lines;
        for (const auto& item : result->methods) {
            lines << QStringLiteral("%1: range %2 MPa (corrected), damage %3, cycles %4")
                         .arg(methodName(item.method),
                              formatNumber(item.pipeline.hot_spot_range_corrected_mpa, 3),
                              formatScientific(item.pipeline.damage.total_damage, 3),
                              formatNumber(item.pipeline.damage.total_cycles, 2));
        }
        resultSummary_->setText(lines.join(QStringLiteral("\n")));
        generateButton_->setEnabled(true);
        setNoteStyle(status_,
                     QStringLiteral("Assessment completed at %1 (UTC).")
                         .arg(relativeTime(model_->lastRunTimestamp())),
                     QStringLiteral("noteOk"));
    } else {
        resultSummary_->clear();
        generateButton_->setEnabled(false);
        setNoteStyle(status_,
                     QStringLiteral("No assessment has been run in this session."),
                     QStringLiteral("note"));
    }

    const bool hasReport = !model_->lastReportHtml().isEmpty();
    openReportButton_->setEnabled(hasReport);
    if (hasReport) {
        setNoteStyle(reportStatus_,
                     QStringLiteral("Report available: %1").arg(model_->lastReportHtml()),
                     QStringLiteral("noteOk"));
    } else {
        setNoteStyle(reportStatus_, QString(), QStringLiteral("note"));
    }
}

void RunAssessmentPage::runAssessment() {
    appendLog(QStringLiteral("Starting assessment..."));
    runButton_->setEnabled(false);
    runProgress_->setVisible(true);
    QString error;
    if (!model_->run(&error)) {
        appendLog(QStringLiteral("FAILED: ") + error);
        setNoteStyle(status_,
                     QStringLiteral("Assessment failed: %1").arg(error),
                     QStringLiteral("noteWarn"));
        runButton_->setEnabled(true);
        runProgress_->setVisible(false);
        showToast(this, QStringLiteral("Assessment failed: %1").arg(error),
                  QStringLiteral("error"), 6000);
        return;
    }
    appendLog(QStringLiteral("Assessment completed successfully."));
    runButton_->setEnabled(true);
    runProgress_->setVisible(false);
    refresh();
    showToast(this, QStringLiteral("Assessment completed successfully."),
              QStringLiteral("ok"), 4000);
    emit navigateRequested(static_cast<int>(PageIndex::Results));
}

void RunAssessmentPage::generateReport() {
    QString error;
    if (!model_->generateReport(reportDirectory_->text(), &error)) {
        setNoteStyle(reportStatus_, error, QStringLiteral("noteWarn"));
        appendLog(QStringLiteral("Report generation failed: ") + error);
        showToast(this, QStringLiteral("Report generation failed: %1").arg(error),
                  QStringLiteral("error"), 6000);
        return;
    }
    appendLog(QStringLiteral("Report written: ") + model_->lastReportHtml());
    showToast(this, QStringLiteral("Report written: %1").arg(QFileInfo(model_->lastReportHtml()).fileName()),
              QStringLiteral("ok"), 4000);
    refresh();
}

void RunAssessmentPage::appendLog(const QString& message) {
    if (log_ == nullptr) return;
    const QString stamp = QTime::currentTime().toString(QStringLiteral("HH:mm:ss"));
    log_->appendPlainText(QStringLiteral("[%1] %2").arg(stamp, message));
}

void RunAssessmentPage::browseReportDirectory() {
    const QString directory = QFileDialog::getExistingDirectory(
        this, QStringLiteral("Choose report output folder"),
        reportDirectory_->text().isEmpty() ? model_->defaultReportDirectory()
                                           : reportDirectory_->text());
    if (!directory.isEmpty()) reportDirectory_->setText(directory);
}

// ---------------------------------------------------------------------------
// Results
// ---------------------------------------------------------------------------
ResultsPage::ResultsPage(ProjectModel* model, QWidget* parent) : PageWidget(model, parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(30, 24, 30, 32);
    root->setSpacing(16);

    auto* header = new PageHeader(
        QStringLiteral("Results"),
        QStringLiteral("Hot-spot histories, rainflow cycles, S-N branches and Miner damage "
                       "for the completed assessment."),
        this);
    header->setBadge(QStringLiteral("EVIDENCE TAGGED"), QStringLiteral("info"));
    auto* report = primaryButton(QStringLiteral("Generate report"), this);
    auto* exportButton = new QPushButton(QStringLiteral("Export data..."), this);
    auto* openButton = new QPushButton(QStringLiteral("Open report"), this);
    auto* folderButton = new QPushButton(QStringLiteral("Open report folder"), this);
    header->actions()->addWidget(exportButton);
    header->actions()->addWidget(openButton);
    header->actions()->addWidget(folderButton);
    header->actions()->addWidget(report);
    root->addWidget(header);

    bodyWidget_ = new QWidget;
    body_ = new QVBoxLayout(bodyWidget_);
    body_->setContentsMargins(0, 0, 0, 0);
    body_->setSpacing(14);
    root->addWidget(bodyWidget_, 1);

    connect(report, &QPushButton::clicked, this, [this] { generateReport(); });
    connect(exportButton, &QPushButton::clicked, this, [this] { exportResults(); });
    connect(openButton, &QPushButton::clicked, this, [this] { openReport(); });
    connect(folderButton, &QPushButton::clicked, this, [this] { openReportFolder(); });
    connect(model_, &ProjectModel::runCompleted, this, [this] { refresh(); });

    refresh();
}

void ResultsPage::refresh() {
    rebuild();
}

void ResultsPage::rebuild() {
    clearLayout(body_);
    const auto* result = model_->result();
    const auto* dataset = model_->resultDataset();
    if (result == nullptr || dataset == nullptr || result->methods.empty()) {
        buildEmptyState(body_);
        return;
    }

    auto* tabs = new QTabWidget(bodyWidget_);
    buildSummaryTab(tabs);
    buildHistoryTab(tabs);
    buildRainflowTab(tabs);
    buildSnTab(tabs);
    body_->addWidget(tabs, 1);

    body_->addWidget(makeNote(
        QStringLiteral("Evidence label: %1. Results are traceable to dataset SHA-256 %2 and "
                       "configuration SHA-256 %3. Synthetic, analytical, CalculiX-derived and "
                       "experimental inputs are never conflated.")
            .arg(originDisplayName(
                QString::fromStdString(result->configuration.provenance.data_origin)))
            .arg(QString::fromStdString(result->dataset_sha256).left(24) + QStringLiteral("..."))
            .arg(QString::fromStdString(result->configuration_sha256).left(24) +
                 QStringLiteral("..."))));
}

void ResultsPage::buildEmptyState(QVBoxLayout* layout) {
    auto* panel = new SectionPanel(
        QStringLiteral("No results yet"),
        QStringLiteral("The results workspace is populated after a successful run."));
    panel->body()->addWidget(makeNote(
        QStringLiteral("Import a dataset, confirm the configuration and run the assessment. "
                       "No placeholder or fabricated results are shown.")));
    auto* run = primaryButton(QStringLiteral("Go to Run Assessment"));
    connect(run, &QPushButton::clicked, this, [this] {
        emit navigateRequested(static_cast<int>(PageIndex::RunAssessment));
    });
    panel->body()->addWidget(makeButtonRow({run}));
    layout->addWidget(panel);
    layout->addStretch();
}

void ResultsPage::buildSummaryTab(QTabWidget* tabs) {
    const auto* result = model_->result();
    const auto* primary = result->primary();
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(14);

    if (primary == nullptr) {
        layout->addWidget(makeNote(QStringLiteral("Primary method missing from the result."),
                                    QStringLiteral("noteWarn")));
        tabs->addTab(page, QStringLiteral("Summary"));
        return;
    }

    // ---- Primary results dashboard (key results up front) ----
    auto* keyResults = new SectionPanel(
        QStringLiteral("Key results"),
        QStringLiteral("Headline figures from this assessment. All values are in engineering "
                       "units; refer to the tabs below for cycle-level detail."));
    auto* keyLayout = new QVBoxLayout;
    keyLayout->setSpacing(10);

    // Hot-spot stress hero card
    auto* hsCard = new QFrame;
    hsCard->setObjectName(QStringLiteral("heroCard"));
    hsCard->setProperty("heroKind", QStringLiteral("range"));
    auto* hsLayout = new QVBoxLayout(hsCard);
    hsLayout->setContentsMargins(16, 14, 16, 14);
    hsLayout->setSpacing(4);
    auto* hsLabel = new QLabel(QStringLiteral("Hot-spot stress"));
    hsLabel->setObjectName(QStringLiteral("heroLabel"));
    auto* hsValue = new QLabel(QStringLiteral("%1 MPa")
                                   .arg(formatNumber(primary->pipeline.hot_spot_range_corrected_mpa, 3)));
    hsValue->setObjectName(QStringLiteral("heroValue"));
    hsValue->setProperty("heroKind", QStringLiteral("range"));
    auto* hsUnit = new QLabel(QStringLiteral("Structural hot-spot stress, thickness-corrected "
                                             "(IIW extrapolation)"));
    hsUnit->setObjectName(QStringLiteral("heroUnit"));
    hsLayout->addWidget(hsLabel);
    hsLayout->addWidget(hsValue);
    hsLayout->addWidget(hsUnit);

    // Miner damage hero card
    const bool critical = primary->pipeline.damage.critical;
    auto* dCard = new QFrame;
    dCard->setObjectName(QStringLiteral("heroCard"));
    dCard->setProperty("heroKind", critical ? QStringLiteral("critical") : QStringLiteral("ok"));
    auto* dLayout = new QVBoxLayout(dCard);
    dLayout->setContentsMargins(16, 14, 16, 14);
    dLayout->setSpacing(4);
    auto* dLabel = new QLabel(QStringLiteral("Miner damage"));
    dLabel->setObjectName(QStringLiteral("heroLabel"));
    auto* dValue = new QLabel(QStringLiteral("%1")
                                  .arg(formatScientific(primary->pipeline.damage.total_damage, 3)));
    dValue->setObjectName(QStringLiteral("heroValue"));
    dValue->setProperty("heroKind", critical ? QStringLiteral("critical") : QStringLiteral("ok"));
    auto* dUnit = new QLabel(QStringLiteral("Palmgren-Miner cumulative damage index "
                                            "(D >= 1 is a codified design index)"));
    dUnit->setObjectName(QStringLiteral("heroUnit"));
    dLayout->addWidget(dLabel);
    dLayout->addWidget(dValue);
    dLayout->addWidget(dUnit);

    // Conventional interpretation note
    auto* dNote = new QLabel(
        critical
            ? QStringLiteral("<b>Criticality flagged (D >= 1):</b> codified design index reached; "
                               "review design or loading. Not a universal physical failure threshold.")
            : QStringLiteral("<b>Below criticality (D < 1):</b> cumulative damage is below the "
                               "codified design index for this assessment."));
    dNote->setObjectName(QStringLiteral("heroNote"));
    dNote->setWordWrap(true);
    dNote->setTextFormat(Qt::RichText);
    dLayout->addWidget(dNote);

    auto* keyRow = new QHBoxLayout;
    keyRow->setSpacing(16);
    keyRow->addWidget(hsCard, 1);
    keyRow->addWidget(dCard, 1);
    keyLayout->addLayout(keyRow);
    keyResults->body()->addLayout(keyLayout);
    layout->addWidget(keyResults);

    // Existing metric cards (secondary detail)
    auto* rangeCard = new MetricCard;
    rangeCard->setData(QStringLiteral("Hot-spot range"),
                       formatNumber(primary->pipeline.hot_spot_range_corrected_mpa, 3),
                       QStringLiteral("MPa, thickness-corrected"), QStringLiteral("ok"));
    auto* damageCard = new MetricCard;
    damageCard->setData(QStringLiteral("Miner damage"),
                        formatScientific(primary->pipeline.damage.total_damage, 3),
                        QStringLiteral("Palmgren-Miner index"),
                        primary->pipeline.damage.critical ? QStringLiteral("critical")
                                                          : QStringLiteral("ok"));
    auto* cycleCard = new MetricCard;
    cycleCard->setData(QStringLiteral("Rainflow cycles"),
                       formatNumber(primary->pipeline.damage.total_cycles, 2),
                       QStringLiteral("weighted cycles"),
                       QStringLiteral("ok"));
    auto* thicknessCard = new MetricCard;
    thicknessCard->setData(QStringLiteral("Thickness factor"),
                           formatNumber(primary->pipeline.thickness_factor, 4),
                           QStringLiteral("t = %1 mm")
                               .arg(formatNumber(
                                   result->configuration.geometry.plate_thickness_mm, 2)),
                           QStringLiteral("ok"));
    layout->addWidget(makeMetricRow({rangeCard, damageCard, cycleCard, thicknessCard}));

    auto* methods = new SectionPanel(
        QStringLiteral("Method results"),
        QStringLiteral("IIW nominal reference distances are fixed; weights are recomputed "
                       "from the distances."));
    auto* table = new QTableWidget;
    setupTable(table,
               {QStringLiteral("Method"), QStringLiteral("X/t"),
                QStringLiteral("Range uncorrected [MPa]"),
                QStringLiteral("Range corrected [MPa]"), QStringLiteral("Max [MPa]"),
                QStringLiteral("Min [MPa]"), QStringLiteral("Factor"),
                QStringLiteral("Damage"), QStringLiteral("Cycles")});
    for (const auto& item : result->methods) {
        appendTableRow(table,
                       {methodName(item.method),
                        ratioListText(item.pipeline.reference_ratios),
                        formatNumber(item.pipeline.hot_spot_range_uncorrected_mpa, 4),
                        formatNumber(item.pipeline.hot_spot_range_corrected_mpa, 4),
                        formatNumber(item.pipeline.max_hot_spot_corrected_mpa, 4),
                        formatNumber(item.pipeline.min_hot_spot_corrected_mpa, 4),
                        formatNumber(item.pipeline.thickness_factor, 5),
                        formatScientific(item.pipeline.damage.total_damage, 4),
                        formatNumber(item.pipeline.damage.total_cycles, 2)});
    }
    fitTableRows(table);
    methods->body()->addWidget(table);
    layout->addWidget(methods);

    const MethodComparison comparison = result->comparison();
    if (comparison.available) {
        auto* compare = new SectionPanel(
            QStringLiteral("Linear / quadratic comparison"),
            QStringLiteral("Difference between the two IIW extrapolation procedures for the "
                           "same history."));
        auto* form = makeForm();
        form->addRow(QStringLiteral("Linear hot-spot range"),
                     new QLabel(QStringLiteral("%1 MPa")
                                    .arg(formatNumber(comparison.linear_hot_spot_range_mpa, 4))));
        form->addRow(QStringLiteral("Quadratic hot-spot range"),
                     new QLabel(QStringLiteral("%1 MPa")
                                    .arg(formatNumber(comparison.quadratic_hot_spot_range_mpa,
                                                      4))));
        form->addRow(QStringLiteral("Stress difference"),
                     new QLabel(QStringLiteral("%1 MPa (%2 %)")
                                    .arg(formatNumber(comparison.sigma_difference_mpa, 4),
                                         formatPercent(
                                             comparison.sigma_relative_difference_percent,
                                             3))));
        form->addRow(QStringLiteral("Damage difference"),
                     new QLabel(QStringLiteral("%1 (%2 %)")
                                    .arg(formatScientific(comparison.damage_difference, 4),
                                         formatPercent(
                                             comparison.damage_relative_difference_percent,
                                             3))));
        compare->body()->addLayout(form);
        layout->addWidget(compare);
    }

    auto* provenance = new SectionPanel(
        QStringLiteral("Provenance and audit"),
        QStringLiteral("Hashes and software identity recorded with the result"));
    auto* grid = new QGridLayout;
    grid->setHorizontalSpacing(18);
    grid->setVerticalSpacing(7);
    int row = 0;
    auto addRow = [&](const QString& key, const QString& value, bool selectable = true) {
        auto* keyLabel = new QLabel(QStringLiteral("<b>%1</b>").arg(key.toHtmlEscaped()));
        keyLabel->setTextFormat(Qt::RichText);
        grid->addWidget(keyLabel, row, 0, Qt::AlignRight | Qt::AlignTop);
        auto* valueLabel = new QLabel(value);
        valueLabel->setWordWrap(true);
        if (selectable) valueLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        grid->addWidget(valueLabel, row, 1);
        ++row;
    };
    const auto& config = result->configuration;
    addRow(QStringLiteral("Data origin"),
           originDisplayName(QString::fromStdString(config.provenance.data_origin)));
    addRow(QStringLiteral("Source"), QString::fromStdString(config.provenance.source_description));
    addRow(QStringLiteral("Solver"),
           QStringLiteral("%1 %2")
               .arg(QString::fromStdString(config.provenance.solver),
                    QString::fromStdString(config.provenance.solver_version)));
    addRow(QStringLiteral("Stress recovery"),
           QString::fromStdString(config.provenance.stress_recovery));
    addRow(QStringLiteral("Dataset"), QString::fromStdString(result->dataset_path));
    addRow(QStringLiteral("Dataset SHA-256"), QString::fromStdString(result->dataset_sha256));
    addRow(QStringLiteral("Configuration SHA-256"),
           QString::fromStdString(result->configuration_sha256));
    addRow(QStringLiteral("Software"), QStringLiteral("%1 (%2, %3)")
                                          .arg(QString::fromStdString(result->software_version),
                                               QString::fromStdString(result->compiler),
                                               QString::fromStdString(result->build_type)));
    addRow(QStringLiteral("Samples"), QString::number(static_cast<qlonglong>(result->sample_count)));
    provenance->body()->addLayout(grid);
    layout->addWidget(provenance);

    if (!result->warnings.empty()) {
        auto* warnings = new SectionPanel(QStringLiteral("Scientific caveats"));
        for (const auto& warning : result->warnings) {
            warnings->body()->addWidget(
                makeNote(QString::fromStdString(warning), QStringLiteral("noteWarn")));
        }
        layout->addWidget(warnings);
    }

    layout->addStretch();
    tabs->addTab(page, QStringLiteral("Summary"));
}

void ResultsPage::buildHistoryTab(QTabWidget* tabs) {
    const auto* result = model_->result();
    const auto* dataset = model_->resultDataset();
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(14);

    if (dataset == nullptr || dataset->sampleCount() == 0) {
        layout->addWidget(makeNote(QStringLiteral("No dataset is attached to this result."),
                                   QStringLiteral("noteWarn")));
        layout->addStretch();
        tabs->addTab(page, QStringLiteral("Hot-spot history"));
        return;
    }

    auto* plot = new PlotWidget(page);
    plot->setTitle(QStringLiteral("Thickness-corrected hot-spot stress history"));
    plot->setAxisTitles(QStringLiteral("Time [s]"), QStringLiteral("Hot-spot stress [MPa]"));
    QVector<PlotSeries> series;
    const QVector<QColor> colors{hsa::gui::palette().navy, hsa::gui::palette().teal, hsa::gui::palette().amber};
    const auto& time = dataset->time();
    int colorIndex = 0;
    for (const auto& item : result->methods) {
        const auto& values = item.pipeline.hot_spot_corrected_mpa;
        if (values.size() != time.size()) continue;
        series.push_back(seriesFromValues(methodName(item.method), time, values,
                                          colors.at(colorIndex % colors.size())));
        ++colorIndex;
    }
    plot->setSeries(series);
    layout->addWidget(plot, 1);

    auto* summary = new SectionPanel(
        QStringLiteral("Extrema"),
        QStringLiteral("Times and reference stresses recorded at the corrected extrema"));
    auto* table = new QTableWidget;
    setupTable(table,
               {QStringLiteral("Method"), QStringLiteral("Max [MPa]"),
                QStringLiteral("Time at max [s]"), QStringLiteral("Min [MPa]"),
                QStringLiteral("Time at min [s]"), QStringLiteral("At max x/t"),
                QStringLiteral("At min x/t")});
    for (const auto& item : result->methods) {
        const auto& pipeline = item.pipeline;
        appendTableRow(table,
                       {methodName(item.method),
                        formatNumber(pipeline.max_hot_spot_corrected_mpa, 4),
                        formatNumber(pipeline.time_at_max_hot_spot_s, 4),
                        formatNumber(pipeline.min_hot_spot_corrected_mpa, 4),
                        formatNumber(pipeline.time_at_min_hot_spot_s, 4),
                        ratioListText(pipeline.reference_ratios),
                        ratioListText(pipeline.reference_ratios)});
    }
    fitTableRows(table);
    summary->body()->addWidget(table);
    layout->addWidget(summary);

    tabs->addTab(page, QStringLiteral("Hot-spot history"));
}

void ResultsPage::buildRainflowTab(QTabWidget* tabs) {
    const auto* result = model_->result();
    const auto* primary = result->primary();
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(14);

    if (primary == nullptr) {
        layout->addWidget(makeNote(QStringLiteral("Primary method missing."),
                                   QStringLiteral("noteWarn")));
        layout->addStretch();
        tabs->addTab(page, QStringLiteral("Rainflow"));
        return;
    }

    const auto& histogram = primary->pipeline.histogram;
    auto* fullCard = new MetricCard;
    fullCard->setData(QStringLiteral("Full cycles"), QString::number(histogram.full_cycle_count),
                      QStringLiteral("weight 1.0"), QStringLiteral("ok"));
    auto* halfCard = new MetricCard;
    halfCard->setData(QStringLiteral("Residual half-cycles"),
                      QString::number(histogram.half_cycle_count),
                      QStringLiteral("weight 0.5"), QStringLiteral("ok"));
    auto* totalCard = new MetricCard;
    totalCard->setData(QStringLiteral("Weighted cycles"),
                       formatNumber(histogram.total_cycles, 2),
                       QStringLiteral("weighted count"), QStringLiteral("ok"));
    auto* rangeCard = new MetricCard;
    rangeCard->setData(QStringLiteral("Residual range"),
                       formatNumber(histogram.residual_range_mpa, 4),
                       QStringLiteral("MPa"), QStringLiteral("ok"));
    layout->addWidget(makeMetricRow({fullCard, halfCard, totalCard, rangeCard}));

    auto* plot = new PlotWidget(page);
    plot->setTitle(QStringLiteral("Rainflow cycle histogram"));
    plot->setAxisTitles(QStringLiteral("Stress range [MPa]"), QStringLiteral("Cycles"));
    PlotSeries series;
    series.name = QStringLiteral("Binned cycles");
    series.color = hsa::gui::palette().navy;
    for (const auto& bin : histogram.bins) {
        series.x.push_back(bin.range_mpa);
        series.y.push_back(bin.cycles);
    }
    series.drawPoints = true;
    plot->setSeries(QVector<PlotSeries>{series});
    layout->addWidget(plot, 1);

    auto* bins = new SectionPanel(
        QStringLiteral("Cycle bins"),
        QStringLiteral("Convention: %1 | reversals: %2")
            .arg(QString::fromStdString(toString(histogram.convention)))
            .arg(static_cast<qlonglong>(histogram.reversal_count)));
    auto* table = new QTableWidget;
    setupTable(table,
               {QStringLiteral("Range [MPa]"), QStringLiteral("Mean [MPa]"),
                QStringLiteral("Cycles"), QStringLiteral("Full"),
                QStringLiteral("Half")});
    for (const auto& bin : histogram.bins) {
        appendTableRow(table,
                       {formatNumber(bin.range_mpa, 4), formatNumber(bin.mean_mpa, 4),
                        formatNumber(bin.cycles, 2),
                        QString::number(static_cast<qlonglong>(bin.full_cycles)),
                        QString::number(static_cast<qlonglong>(bin.half_cycles))});
    }
    fitTableRows(table);
    bins->body()->addWidget(table);
    layout->addWidget(bins);

    tabs->addTab(page, QStringLiteral("Rainflow"));
}

void ResultsPage::buildSnTab(QTabWidget* tabs) {
    const auto* result = model_->result();
    const auto* primary = result->primary();
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(14);

    const auto& sn = result->configuration.sn;
    auto* parameters = new SectionPanel(
        QStringLiteral("S-N parameters"),
        QStringLiteral("Convention: %1")
            .arg(sn.convention == FatigueConvention::ConstantAmplitude
                     ? QStringLiteral("constant amplitude (CA)")
                     : QStringLiteral("variable amplitude (VA)")));
    auto* form = makeForm();
    form->addRow(QStringLiteral("Fatigue class FAT"),
                 new QLabel(QStringLiteral("%1 MPa").arg(formatNumber(sn.fatigue_class_mpa, 3))));
    form->addRow(QStringLiteral("Primary slope m1"),
                 new QLabel(formatNumber(sn.m1, 3)));
    form->addRow(QStringLiteral("Secondary slope m2"),
                 new QLabel(formatNumber(sn.m2, 3)));
    form->addRow(QStringLiteral("N_C / N_knee / N_cut"),
                 new QLabel(QStringLiteral("%1 / %2 / %3")
                                .arg(formatNumber(sn.n_c, 0), formatNumber(sn.n_knee, 0),
                                     formatNumber(sn.n_cut, 0))));
    try {
        SNCurve curve(sn);
        form->addRow(QStringLiteral("Derived knee stress Δσ_D"),
                     new QLabel(QStringLiteral("%1 MPa")
                                    .arg(formatNumber(curve.kneeStressMpa(), 4))));
        form->addRow(QStringLiteral("Derived cut-off stress Δσ_L"),
                     new QLabel(QStringLiteral("%1 MPa")
                                    .arg(formatNumber(curve.cutOffStressMpa(), 4))));
    } catch (const std::exception&) {
        form->addRow(QStringLiteral("Derived stresses"),
                     new QLabel(QStringLiteral("Not available for the current parameters.")));
    }
    parameters->body()->addLayout(form);
    layout->addWidget(parameters);

    if (primary != nullptr) {
        auto* damage = new SectionPanel(
            QStringLiteral("Miner damage contributions"),
            QStringLiteral("Palmgren-Miner sum over rainflow bins; D >= 1 is a codified "
                           "design index, not a physical failure threshold."));
        auto* table = new QTableWidget;
        setupTable(table,
                   {QStringLiteral("Range [MPa]"), QStringLiteral("Mean [MPa]"),
                    QStringLiteral("Cycles"), QStringLiteral("Life N"),
                    QStringLiteral("n/N"), QStringLiteral("Branch"),
                    QStringLiteral("Contributes")});
        for (const auto& contribution : primary->pipeline.damage.per_bin) {
            appendTableRow(
                table,
                {formatNumber(contribution.range_mpa, 4),
                 formatNumber(contribution.mean_mpa, 4),
                 formatNumber(contribution.cycles, 2),
                 formatNumber(contribution.fatigue_life, 4),
                 formatScientific(contribution.contribution, 4),
                 QString::fromStdString(contribution.branch),
                 contribution.contributes ? QStringLiteral("yes") : QStringLiteral("no")});
        }
        fitTableRows(table);
        damage->body()->addWidget(table);
        layout->addWidget(damage);
    }

    auto* plot = new PlotWidget(page);
    plot->setTitle(QStringLiteral("Configured S-N branches (log-log)"));
    plot->setAxisTitles(QStringLiteral("Stress range [MPa]"), QStringLiteral("Cycles to failure N"));
    try {
        SNCurve curve(sn);
        const double knee = curve.kneeStressMpa();
        const double cut = curve.cutOffStressMpa();
        const double maxRange = primary == nullptr
                                    ? knee * 2.0
                                    : std::max(knee * 1.5,
                                               primary->pipeline.hot_spot_range_corrected_mpa * 1.1);
        PlotSeries primaryBranch;
        primaryBranch.name = QStringLiteral("Primary branch (m1)");
        primaryBranch.color = hsa::gui::palette().navy;
        for (int i = 0; i <= 40; ++i) {
            const double fraction = static_cast<double>(i) / 40.0;
            const double stress = std::exp(std::log(knee) + fraction * (std::log(maxRange) -
                                                                       std::log(knee)));
            primaryBranch.x.push_back(stress);
            primaryBranch.y.push_back(curve.c1() * std::pow(stress, -sn.m1));
        }
        PlotSeries secondaryBranch;
        secondaryBranch.name = QStringLiteral("Secondary branch (m2)");
        secondaryBranch.color = hsa::gui::palette().teal;
        secondaryBranch.dashed = true;
        for (int i = 0; i <= 40; ++i) {
            const double fraction = static_cast<double>(i) / 40.0;
            const double stress = std::exp(std::log(cut) + fraction * (std::log(knee) -
                                                                      std::log(cut)));
            secondaryBranch.x.push_back(stress);
            secondaryBranch.y.push_back(curve.c2() * std::pow(stress, -sn.m2));
        }
        plot->setSeries(QVector<PlotSeries>{primaryBranch, secondaryBranch}, true, true);
    } catch (const std::exception&) {
        plot->setEmptyMessage(QStringLiteral("S-N curve unavailable for these parameters."));
    }
    layout->addWidget(plot, 1);
    layout->addStretch();

    tabs->addTab(page, QStringLiteral("S-N and damage"));
}

void ResultsPage::generateReport() {
    if (!model_->hasResult()) {
        QMessageBox::information(this, QStringLiteral("Report"),
                                 QStringLiteral("Run an assessment first."));
        return;
    }
    const QString directory = QFileDialog::getExistingDirectory(
        this, QStringLiteral("Choose report output folder"), model_->defaultReportDirectory());
    if (directory.isEmpty()) return;
    QString error;
    if (!model_->generateReport(directory, &error)) {
        QMessageBox::warning(this, QStringLiteral("Report"), error);
        return;
    }
    QMessageBox::information(
        this, QStringLiteral("Report generated"),
        QStringLiteral("Offline report written to:\n%1").arg(model_->lastReportHtml()));
}

void ResultsPage::exportResults() {
    const auto* result = model_->result();
    const auto* dataset = model_->resultDataset();
    if (result == nullptr || dataset == nullptr) {
        QMessageBox::information(this, QStringLiteral("Export"),
                                 QStringLiteral("Run an assessment first."));
        return;
    }
    const QString directory = QFileDialog::getExistingDirectory(
        this, QStringLiteral("Choose export folder"), model_->defaultReportDirectory());
    if (directory.isEmpty()) return;
    const auto target = fromQString(directory);
    std::error_code errorCode;
    std::filesystem::create_directories(target, errorCode);
    auto jsonWrite = writeJsonFile(target / "results.json", resultToJson(*result));
    auto csvWrite = writeResultCsvFiles(*result, target);
    auto historyWrite = writeHotSpotHistoryCsv(*dataset, *result, target);
    if (!jsonWrite || !csvWrite || !historyWrite) {
        QMessageBox::warning(this, QStringLiteral("Export"),
                             QStringLiteral("One or more export files could not be written."));
        return;
    }
    QMessageBox::information(this, QStringLiteral("Export complete"),
                             QStringLiteral("Results exported to:\n%1").arg(directory));
}

void ResultsPage::openReport() {
    const QString html = model_->lastReportHtml();
    if (html.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Open report"),
                                 QStringLiteral("Generate a report first."));
        return;
    }
    QDesktopServices::openUrl(QUrl::fromLocalFile(html));
}

void ResultsPage::openReportFolder() {
    const QString directory = model_->lastReportDirectory();
    if (directory.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Open folder"),
                                 QStringLiteral("Generate a report first."));
        return;
    }
    QDesktopServices::openUrl(QUrl::fromLocalFile(directory));
}

// ---------------------------------------------------------------------------
// Sensitivity
// ---------------------------------------------------------------------------
SensitivityPage::SensitivityPage(ProjectModel* model, QWidget* parent)
    : PageWidget(model, parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(30, 24, 30, 32);
    root->setSpacing(16);

    auto* header = new PageHeader(
        QStringLiteral("Sensitivity Analysis"),
        QStringLiteral("Deterministic reference-distance sweeps with sampled damage bounds "
                       "and containment diagnostics."),
        this);
    header->setBadge(QStringLiteral("NOT PROBABILISTIC"), QStringLiteral("warn"));
    auto* configure = new QPushButton(QStringLiteral("Configure sweep"), this);
    header->actions()->addWidget(configure);
    root->addWidget(header);

    root->addWidget(makeNote(
        QStringLiteral("This page reports a deterministic sensitivity study. Intervals describe "
                       "an analyst-chosen variation of the IIW reference distances; they are "
                       "not measurement uncertainties, confidence intervals or a "
                       "probabilistic propagation."),
        QStringLiteral("noteWarn")));

    bodyWidget_ = new QWidget;
    body_ = new QVBoxLayout(bodyWidget_);
    body_->setContentsMargins(0, 0, 0, 0);
    body_->setSpacing(14);
    root->addWidget(bodyWidget_, 1);

    connect(configure, &QPushButton::clicked, this, [this] {
        emit navigateRequested(static_cast<int>(PageIndex::Configuration));
    });
    connect(model_, &ProjectModel::runCompleted, this, [this] { refresh(); });

    refresh();
}

void SensitivityPage::refresh() {
    clearLayout(body_);
    const auto* result = model_->result();
    if (result == nullptr || result->methods.empty()) {
        auto* panel = new SectionPanel(QStringLiteral("No sensitivity results"),
                                       QStringLiteral("Run an assessment with the sweep "
                                                      "enabled."));
        panel->body()->addWidget(makeNote(
            QStringLiteral("Enable the reference-distance sweep on the configuration page "
                           "before running the assessment.")));
        auto* run = primaryButton(QStringLiteral("Go to Configuration"));
        connect(run, &QPushButton::clicked, this, [this] {
            emit navigateRequested(static_cast<int>(PageIndex::Configuration));
        });
        panel->body()->addWidget(makeButtonRow({run}));
        body_->addWidget(panel);
        body_->addStretch();
        return;
    }

    if (result->robustness.empty()) {
        auto* panel = new SectionPanel(QStringLiteral("Sweep not enabled"));
        panel->body()->addWidget(makeNote(
            QStringLiteral("The assessment ran without a reference-distance sensitivity "
                           "study. No bounds are shown because none were computed."),
            QStringLiteral("noteWarn")));
        body_->addWidget(panel);
        body_->addStretch();
        return;
    }

    for (std::size_t methodIndex = 0; methodIndex < result->robustness.size(); ++methodIndex) {
        const auto& study = result->robustness[methodIndex];
        const QString methodLabel =
            methodIndex < result->methods.size()
                ? methodName(result->methods[methodIndex].method)
                : QStringLiteral("Method %1").arg(static_cast<int>(methodIndex + 1));
        auto* panel = new SectionPanel(
            methodLabel + QStringLiteral(" reference-distance sensitivity"),
            QStringLiteral("Deterministic sample grid: %1 sample(s)")
                .arg(static_cast<int>(study.samples.size())));

        if (!study.enabled || study.samples.empty()) {
            panel->body()->addWidget(makeNote(
                QStringLiteral("The sweep is disabled or produced no samples for this method."),
                QStringLiteral("noteWarn")));
            body_->addWidget(panel);
            continue;
        }

        auto* nominalCard = new MetricCard;
        nominalCard->setData(QStringLiteral("Nominal damage"),
                             formatScientific(study.nominal.damage, 4),
                             QStringLiteral("reference run"), QStringLiteral("ok"));
        auto* minCard = new MetricCard;
        minCard->setData(QStringLiteral("Sampled damage min"),
                         formatScientific(study.sampled_damage_min, 4),
                         QStringLiteral("deterministic bound"), QStringLiteral("ok"));
        auto* maxCard = new MetricCard;
        maxCard->setData(QStringLiteral("Sampled damage max"),
                         formatScientific(study.sampled_damage_max, 4),
                         QStringLiteral("deterministic bound"), QStringLiteral("warn"));
        auto* cornerCard = new MetricCard;
        cornerCard->setData(QStringLiteral("Corner damage max"),
                            formatScientific(study.corner_damage_max, 4),
                            QStringLiteral("interval corners"), QStringLiteral("warn"));
        panel->body()->addWidget(
            makeMetricRow({nominalCard, minCard, maxCard, cornerCard}));

        const bool containment = study.stress_containment_ok && study.damage_containment_ok &&
                                 study.nominal_inside_sampled_damage;
        panel->body()->addWidget(makeNote(
            containment
                ? QStringLiteral("Containment checks passed: the nominal result lies inside the "
                                 "sampled bounds and no stress containment violation was "
                                 "recorded.")
                : QStringLiteral("Containment warning: at least one sampled result lies outside "
                                 "the expected bounds. Treat the reported interval cautiously."),
            containment ? QStringLiteral("noteOk") : QStringLiteral("noteWarn")));

        auto* table = new QTableWidget;
        setupTable(table,
                   {QStringLiteral("Sample"), QStringLiteral("Reference x/t"),
                    QStringLiteral("Corner"), QStringLiteral("Max stress [MPa]"),
                    QStringLiteral("Min stress [MPa]"), QStringLiteral("Range [MPa]"),
                    QStringLiteral("Damage"), QStringLiteral("Cycles")});
        for (std::size_t sampleIndex = 0; sampleIndex < study.samples.size(); ++sampleIndex) {
            const auto& sample = study.samples[sampleIndex];
            const QString label = sample.nominal
                                      ? QStringLiteral("Nominal")
                                      : (sample.corner
                                             ? QStringLiteral("Corner")
                                             : QStringLiteral("Sample %1")
                                                   .arg(static_cast<int>(sampleIndex + 1)));
            appendTableRow(table,
                           {label, ratioListText(sample.reference_ratios),
                            sample.corner ? QStringLiteral("yes") : QStringLiteral("no"),
                            formatNumber(sample.max_hot_spot_mpa, 4),
                            formatNumber(sample.min_hot_spot_mpa, 4),
                            formatNumber(sample.hot_spot_range_mpa, 4),
                            formatScientific(sample.damage, 4),
                            formatNumber(sample.total_cycles, 2)});
        }
        fitTableRows(table);
        panel->body()->addWidget(table);

        auto* plot = new PlotWidget(panel);
        plot->setTitle(QStringLiteral("Damage across deterministic samples"));
        plot->setAxisTitles(QStringLiteral("Sample index"), QStringLiteral("Damage"));
        QVector<PlotBar> bars;
        for (std::size_t sampleIndex = 0; sampleIndex < study.samples.size(); ++sampleIndex) {
            const auto& sample = study.samples[sampleIndex];
            PlotBar bar;
            bar.label = QString::number(static_cast<int>(sampleIndex + 1));
            bar.value = sample.damage;
            bar.color = sample.nominal ? hsa::gui::palette().teal : hsa::gui::palette().navy;
            bars.push_back(bar);
        }
        plot->setBars(bars);
        panel->body()->addWidget(plot);

        for (const auto& warning : study.warnings) {
            panel->body()->addWidget(
                makeNote(QString::fromStdString(warning), QStringLiteral("noteWarn")));
        }
        body_->addWidget(panel);
    }

    body_->addWidget(makeNote(
        QStringLiteral("Reporting rule: sampled damage minima and maxima are descriptive bounds "
                       "over the chosen grid. They are not a rigorous interval, not a "
                       "statistical confidence interval and not experimental scatter.")));
    body_->addStretch();
}

// ---------------------------------------------------------------------------
// Mesh Study
// ---------------------------------------------------------------------------
MeshStudyPage::MeshStudyPage(ProjectModel* model, QWidget* parent)
    : PageWidget(model, parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(30, 24, 30, 32);
    root->setSpacing(16);

    auto* header = new PageHeader(
        QStringLiteral("Mesh Study"),
        QStringLiteral("Tabulate hot-spot stresses for three mesh levels and apply the "
                       "grid convergence index only when its assumptions hold."),
        this);
    header->setBadge(QStringLiteral("GCI GUARDED"), QStringLiteral("warn"));
    auto* preset = new QPushButton(QStringLiteral("Illustrative preset"), this);
    auto* analyzeButton = primaryButton(QStringLiteral("Analyze"), this);
    header->actions()->addWidget(preset);
    header->actions()->addWidget(analyzeButton);
    root->addWidget(header);

    root->addWidget(makeNote(
        QStringLiteral("Enter values from an actual mesh-convergence study. The built-in "
                       "preset is synthetic and exists only to demonstrate the interval logic. "
                       "No finite-element result is fabricated by this application."),
        QStringLiteral("noteWarn")));

    auto* levelsPanel = new SectionPanel(
        QStringLiteral("Mesh levels"),
        QStringLiteral("Use strictly decreasing characteristic sizes; at least two levels are "
                       "needed for a trend, exactly three uniform levels for GCI."));
    levels_ = new QTableWidget;
    setupTable(levels_,
               {QStringLiteral("Level"), QStringLiteral("Characteristic size h [mm]"),
                QStringLiteral("Hot-spot stress [MPa]"), QStringLiteral("Provenance")});
    levels_->setEditTriggers(QAbstractItemView::DoubleClicked |
                             QAbstractItemView::EditKeyPressed |
                             QAbstractItemView::AnyKeyPressed);
    levels_->setMinimumHeight(170);
    levelsPanel->body()->addWidget(levels_);
    auto* clear = new QPushButton(QStringLiteral("Clear levels"));
    levelsPanel->body()->addWidget(makeButtonRow({clear}));
    root->addWidget(levelsPanel);

    auto* results = new SectionPanel(
        QStringLiteral("Convergence diagnostics"),
        QStringLiteral("Observed convergence only; not proof of physical accuracy"));
    gciSummary_ = new QLabel;
    gciSummary_->setWordWrap(true);
    gciSummary_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    results->body()->addWidget(gciSummary_);
    comparisons_ = new QTableWidget;
    setupTable(comparisons_,
               {QStringLiteral("Level"), QStringLiteral("h [mm]"),
                QStringLiteral("Stress [MPa]"), QStringLiteral("vs coarse [%]"),
                QStringLiteral("vs previous [%]"), QStringLiteral("Monotonic step")});
    comparisons_->setMinimumHeight(160);
    results->body()->addWidget(comparisons_);
    notes_ = new QLabel;
    notes_->setWordWrap(true);
    notes_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    results->body()->addWidget(notes_);
    provenance_ = new QLabel;
    provenance_->setWordWrap(true);
    provenance_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    results->body()->addWidget(provenance_);
    root->addWidget(results);

    // Documented 12-run welded-specimen mesh-study matrix (thesis Chapter 6)
    auto* matrixPanel = new SectionPanel(
        QStringLiteral("Documented welded-specimen study matrix"),
        QStringLiteral("Thesis Chapter 6: 12-run fractional-factorial mesh study on the "
                       "fillet-welded plate specimen. Reference configuration only."));
    matrixPanel->body()->addWidget(makeNote(
        QStringLiteral("Mesh levels: Coarse = 2 mm, Medium = 1 mm, Refined = 0.5 mm "
                       "(characteristic element size). Weld leg = 8 mm, plate thickness = 10 mm.")));
    auto* matrixTable = new QTableWidget;
    setupTable(matrixTable,
               {QStringLiteral("Run"), QStringLiteral("Mesh"), QStringLiteral("Weld"),
                QStringLiteral("Method"), QStringLiteral("Reference")});
    const QStringList matrixRows = {
        QStringLiteral("1"), QStringLiteral("Coarse"), QStringLiteral("With fillet"),
        QStringLiteral("Linear"), QStringLiteral("Nominal"),
        QStringLiteral("2"), QStringLiteral("Coarse"), QStringLiteral("Without fillet"),
        QStringLiteral("Linear"), QStringLiteral("Nominal"),
        QStringLiteral("3"), QStringLiteral("Medium"), QStringLiteral("With fillet"),
        QStringLiteral("Linear"), QStringLiteral("Nominal"),
        QStringLiteral("4"), QStringLiteral("Medium"), QStringLiteral("Without fillet"),
        QStringLiteral("Linear"), QStringLiteral("Nominal"),
        QStringLiteral("5"), QStringLiteral("Refined"), QStringLiteral("With fillet"),
        QStringLiteral("Linear"), QStringLiteral("Nominal"),
        QStringLiteral("6"), QStringLiteral("Refined"), QStringLiteral("Without fillet"),
        QStringLiteral("Linear"), QStringLiteral("Nominal"),
        QStringLiteral("7"), QStringLiteral("Medium"), QStringLiteral("With fillet"),
        QStringLiteral("Quadratic"), QStringLiteral("Nominal"),
        QStringLiteral("8"), QStringLiteral("Medium"), QStringLiteral("Without fillet"),
        QStringLiteral("Quadratic"), QStringLiteral("Nominal"),
        QStringLiteral("9"), QStringLiteral("Medium"), QStringLiteral("With fillet"),
        QStringLiteral("Linear"), QStringLiteral("Lower"),
        QStringLiteral("10"), QStringLiteral("Medium"), QStringLiteral("With fillet"),
        QStringLiteral("Linear"), QStringLiteral("Upper"),
        QStringLiteral("11"), QStringLiteral("Medium"), QStringLiteral("With fillet"),
        QStringLiteral("Quadratic"), QStringLiteral("Lower"),
        QStringLiteral("12"), QStringLiteral("Medium"), QStringLiteral("With fillet"),
        QStringLiteral("Quadratic"), QStringLiteral("Upper"),
    };
    for (int r = 0; r < 12; ++r) {
        matrixTable->insertRow(r);
        for (int c = 0; c < 5; ++c) {
            matrixTable->setItem(r, c, new QTableWidgetItem(matrixRows.at(r * 5 + c)));
        }
    }
    matrixTable->horizontalHeader()->setStretchLastSection(true);
    matrixTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    matrixTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    matrixTable->setMinimumHeight(260);
    fitTableRows(matrixTable);
    matrixPanel->body()->addWidget(matrixTable);
    root->addWidget(matrixPanel);

    plot_ = new PlotWidget(this);
    plot_->setEmptyMessage(QStringLiteral("Load or enter mesh levels, then analyze."));
    root->addWidget(plot_, 1);

    root->addWidget(makeNote(
        QStringLiteral("GCI is suppressed when refinement ratios are non-uniform, when "
                       "differences change sign (non-monotonic) or when the apparent order is "
                       "not positive. In those cases the reason is reported instead of a "
                       "fabricated interval.")));

    connect(preset, &QPushButton::clicked, this, [this] { loadIllustrativePreset(); });
    connect(analyzeButton, &QPushButton::clicked, this, [this] { analyze(); });
    connect(clear, &QPushButton::clicked, this, [this] {
        levels_->setRowCount(0);
        analyzed_ = false;
        study_ = MeshStudyResult{};
        model_->setMeshStudy(std::nullopt);
        updateResults();
    });

    updateResults();
}

void MeshStudyPage::refresh() {
    updateResults();
}

void MeshStudyPage::loadIllustrativePreset() {
    levels_->setRowCount(0);
    struct PresetRow {
        const char* name;
        double size;
        double stress;
    };
    const PresetRow rows[] = {{"Coarse", 8.0, 100.0},
                              {"Medium", 4.0, 104.0},
                              {"Fine", 2.0, 105.8}};
    for (const auto& row : rows) {
        const int index = levels_->rowCount();
        levels_->insertRow(index);
        levels_->setItem(index, 0, new QTableWidgetItem(QString::fromLatin1(row.name)));
        levels_->setItem(index, 1,
                         new QTableWidgetItem(QString::number(row.size, 'f', 3)));
        levels_->setItem(index, 2,
                         new QTableWidgetItem(QString::number(row.stress, 'f', 3)));
        levels_->setItem(index, 3,
                         new QTableWidgetItem(QStringLiteral(
                             "Synthetic illustration - no FEA solver was executed")));
    }
    analyze();
}

void MeshStudyPage::analyze() {
    MeshStudyData data;
    data.title = QStringLiteral("User-defined mesh study").toStdString();
    data.description =
        "Values entered in the desktop mesh-study table. Provenance is supplied by the user.";
    data.origin = DataOrigin::Synthetic;
    data.feaExecuted = false;
    data.solver = "Not executed";
    data.solverVersion = "-";

    for (int row = 0; row < levels_->rowCount(); ++row) {
        auto* nameItem = levels_->item(row, 0);
        auto* sizeItem = levels_->item(row, 1);
        auto* stressItem = levels_->item(row, 2);
        auto* provenanceItem = levels_->item(row, 3);
        bool sizeOk = false;
        bool stressOk = false;
        const double size = sizeItem == nullptr ? 0.0 : sizeItem->text().toDouble(&sizeOk);
        const double stress =
            stressItem == nullptr ? 0.0 : stressItem->text().toDouble(&stressOk);
        if (!sizeOk || !stressOk || size <= 0.0) continue;
        MeshLevel level;
        level.name = nameItem == nullptr ? std::string("Level")
                                         : nameItem->text().toStdString();
        level.characteristic_size_mm = size;
        level.hot_spot_stress_mpa = stress;
        level.provenance = provenanceItem == nullptr
                               ? std::string("User-supplied")
                               : provenanceItem->text().toStdString();
        data.levels.push_back(level);
    }

    if (data.levels.size() < 2) {
        analyzed_ = false;
        study_ = MeshStudyResult{};
        model_->setMeshStudy(std::nullopt);
        updateResults();
        return;
    }

    study_ = MeshStudyAnalyzer::analyze(data);
    analyzed_ = true;
    model_->setMeshStudy(study_);
    updateResults();
}

void MeshStudyPage::updateResults() {
    if (comparisons_ == nullptr) return;
    clearTable(comparisons_);
    for (const auto& comparison : study_.comparisons) {
        appendTableRow(
            comparisons_,
            {QString::fromStdString(comparison.name),
             formatNumber(comparison.characteristic_size_mm, 4),
             formatNumber(comparison.hot_spot_stress_mpa, 4),
             formatPercent(comparison.relative_to_coarse_percent, 3),
             formatPercent(comparison.relative_to_previous_percent, 3),
             comparison.monotonic_step ? QStringLiteral("yes") : QStringLiteral("no")});
    }
    fitTableRows(comparisons_);

    QStringList summary;
    if (!analyzed_ || study_.data.levels.size() < 2) {
        summary << QStringLiteral("Not analyzed: enter at least two valid mesh levels.");
        if (gciSummary_ != nullptr) {
            setNoteStyle(gciSummary_, summary.join(QStringLiteral("\n")), QStringLiteral("note"));
        }
        if (notes_ != nullptr) notes_->clear();
        if (provenance_ != nullptr) provenance_->clear();
        if (plot_ != nullptr) {
            plot_->clear();
            plot_->setEmptyMessage(QStringLiteral("Load or enter mesh levels, then analyze."));
        }
        return;
    }

    summary << QStringLiteral("Coarse-to-fine change: %1")
                   .arg(formatPercent(study_.coarse_to_fine_change_percent, 3));
    summary << (study_.monotonic ? QStringLiteral("Monotonic trend: yes")
                                 : QStringLiteral("Monotonic trend: no"));
    if (study_.gci.available) {
        summary << QStringLiteral(
                       "GCI (fine): %1 | GCI (medium): %2 | apparent order: %3")
                       .arg(formatPercent(study_.gci.gci_fine_percent, 3),
                            formatPercent(study_.gci.gci_medium_percent, 3),
                            formatNumber(study_.gci.apparent_order, 3));
        summary << QStringLiteral("Richardson extrapolated value: %1 MPa")
                       .arg(formatNumber(study_.gci.extrapolated_value_mpa, 4));
    } else {
        summary << QStringLiteral("GCI not applied: %1")
                       .arg(QString::fromStdString(study_.gci.reason));
    }
    setNoteStyle(gciSummary_, summary.join(QStringLiteral("\n")),
                 study_.gci.available ? QStringLiteral("noteOk") : QStringLiteral("noteWarn"));

    QStringList notes;
    for (const auto& note : study_.notes) notes << QString::fromStdString(note);
    for (const auto& warning : study_.gci.warnings) notes << QString::fromStdString(warning);
    if (notes_ != nullptr) {
        notes_->setText(notes.join(QStringLiteral("\n")));
        notes_->setObjectName(notes.isEmpty() ? QStringLiteral("pageSubtitle")
                                              : QStringLiteral("note"));
        repolish(notes_);
    }

    if (provenance_ != nullptr) {
        provenance_->setText(
            QStringLiteral("Origin: %1 | Solver: %2 %3 | FEA executed: %4")
                .arg(originDisplayName(QString::fromStdString(toString(study_.data.origin))),
                     QString::fromStdString(study_.data.solver),
                     QString::fromStdString(study_.data.solverVersion),
                     study_.data.feaExecuted ? QStringLiteral("yes") : QStringLiteral("no")));
    }

    if (plot_ != nullptr) {
        PlotSeries series;
        series.name = QStringLiteral("Hot-spot stress");
        series.color = hsa::gui::palette().navy;
        series.drawPoints = true;
        for (const auto& level : study_.data.levels) {
            series.x.push_back(level.characteristic_size_mm);
            series.y.push_back(level.hot_spot_stress_mpa);
        }
        QVector<PlotSeries> all{series};
        if (study_.gci.available) {
            PlotSeries extrapolated;
            extrapolated.name = QStringLiteral("Richardson extrapolation");
            extrapolated.color = hsa::gui::palette().teal;
            extrapolated.drawPoints = true;
            extrapolated.drawLine = false;
            extrapolated.x.push_back(0.0);
            extrapolated.y.push_back(study_.gci.extrapolated_value_mpa);
            all.push_back(extrapolated);
        }
        plot_->setTitle(QStringLiteral("Hot-spot stress versus mesh size"));
        plot_->setAxisTitles(QStringLiteral("Characteristic size h [mm]"),
                             QStringLiteral("Hot-spot stress [MPa]"));
        plot_->setSeries(all);
    }
}

// ---------------------------------------------------------------------------
// Benchmark Centre
// ---------------------------------------------------------------------------
BenchmarkPage::BenchmarkPage(ProjectModel* model, QWidget* parent) : PageWidget(model, parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(30, 24, 30, 32);
    root->setSpacing(16);

    auto* header = new PageHeader(
        QStringLiteral("Benchmark Centre"),
        QStringLiteral("AV1-AV10 analytical verification cases and the status of independent "
                       "comparisons."),
        this);
    header->setBadge(QStringLiteral("TRACEABLE"), QStringLiteral("analytical"));
    auto* run = primaryButton(QStringLiteral("Run verification"), this);
    header->actions()->addWidget(run);
    root->addWidget(header);

    root->addWidget(makeNote(
        QStringLiteral("The verification runner evaluates the same code paths used by the "
                       "application. Passing checks demonstrate consistency with the stated "
                       "analytical invariants; they are not experimental validation.")));

    summary_ = new QLabel;
    summary_->setWordWrap(true);
    summary_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    root->addWidget(summary_);

    table_ = new QTableWidget;
    setupTable(table_,
               {QStringLiteral("ID"), QStringLiteral("Case"), QStringLiteral("Category"),
                QStringLiteral("Status"), QStringLiteral("Expected"),
                QStringLiteral("Actual"), QStringLiteral("Tolerance"),
                QStringLiteral("Notes")});
    root->addWidget(table_, 1);

    auto* external = new SectionPanel(
        QStringLiteral("Independent benchmark references"),
        QStringLiteral("External comparisons are reported honestly, including pending work"));
    auto* referenceTable = new QTableWidget;
    setupTable(referenceTable,
               {QStringLiteral("Reference"), QStringLiteral("Scope"),
                QStringLiteral("Status"), QStringLiteral("Evidence")});
    appendTableRow(referenceTable,
                   {QStringLiteral("IIW extrapolation weights"), QStringLiteral("AV1-AV3"),
                    QStringLiteral("PASS"),
                    QStringLiteral("Exact rational 5/3, -2/3 and 63/25, -56/25, 18/25")});
    appendTableRow(referenceTable,
                   {QStringLiteral("py_fatigue comparison"), QStringLiteral("Independent S-N"),
                    QStringLiteral("PENDING"),
                    QStringLiteral("Comparison script prepared; result not yet recorded in "
                                   "this build")});
    appendTableRow(referenceTable,
                   {QStringLiteral("CalculiX mesh study"), QStringLiteral("FEA workflow"),
                    QStringLiteral("PENDING"),
                    QStringLiteral("Solver smoke test only; twelve-run study not executed")});
    fitTableRows(referenceTable);
    external->body()->addWidget(referenceTable);
    root->addWidget(external);

    connect(run, &QPushButton::clicked, this, [this] { runVerification(); });
    connect(model_, &ProjectModel::projectReset, this, [this] { refresh(); });

    refresh();
}

void BenchmarkPage::refresh() {
    runVerification();
}

void BenchmarkPage::runVerification() {
    const VerificationReport report = model_->runVerification();
    setupTable(table_,
               {QStringLiteral("ID"), QStringLiteral("Case"), QStringLiteral("Category"),
                QStringLiteral("Status"), QStringLiteral("Expected"),
                QStringLiteral("Actual"), QStringLiteral("Tolerance"),
                QStringLiteral("Notes")});
    for (const auto& item : report.cases) {
        appendTableRow(table_,
                       {QString::fromStdString(item.id), QString::fromStdString(item.name),
                        QString::fromStdString(item.category),
                        QString::fromStdString(BenchmarkRunner::statusName(item.status)),
                        QString::fromStdString(item.expected),
                        QString::fromStdString(item.actual),
                        QString::fromStdString(item.tolerance),
                        QString::fromStdString(item.notes)});
        const int row = table_->rowCount() - 1;
        if (auto* statusItem = table_->item(row, 3)) {
            if (item.status == VerificationStatus::Passed) {
                statusItem->setForeground(hsa::gui::palette().green);
            } else if (item.status == VerificationStatus::Failed) {
                statusItem->setForeground(hsa::gui::palette().red);
            } else {
                statusItem->setForeground(hsa::gui::palette().amber);
            }
        }
    }
    fitTableRows(table_);
    setNoteStyle(summary_,
                 QStringLiteral("%1 passed, %2 failed, %3 not run.")
                     .arg(report.passed)
                     .arg(report.failed)
                     .arg(report.notRun),
                 report.failed == 0 && report.notRun == 0 ? QStringLiteral("noteOk")
                                                          : QStringLiteral("noteWarn"));
}

// ---------------------------------------------------------------------------
// Project History
// ---------------------------------------------------------------------------
HistoryPage::HistoryPage(ProjectModel* model, QWidget* parent) : PageWidget(model, parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(30, 24, 30, 32);
    root->setSpacing(16);

    auto* header = new PageHeader(
        QStringLiteral("Project History"),
        QStringLiteral("Session-independent run log with report links and configuration "
                       "hashes."),
        this);
    header->setBadge(QStringLiteral("LOCAL"), QStringLiteral("info"));
    auto* openButton = new QPushButton(QStringLiteral("Open report"), this);
    auto* folderButton = new QPushButton(QStringLiteral("Open folder"), this);
    auto* clearButton = new QPushButton(QStringLiteral("Clear history"), this);
    clearButton->setProperty("danger", true);
    header->actions()->addWidget(openButton);
    header->actions()->addWidget(folderButton);
    header->actions()->addWidget(clearButton);
    root->addWidget(header);

    root->addWidget(makeNote(
        QStringLiteral("History is stored locally in the application data directory. It records "
                       "what was run, not a re-execution of the assessment; open the report or "
                       "export to inspect the full provenance.")));

    summary_ = new QLabel;
    summary_->setWordWrap(true);
    root->addWidget(summary_);

    table_ = new QTableWidget;
    setupTable(table_,
               {QStringLiteral("Run (UTC)"), QStringLiteral("Assessment"),
                QStringLiteral("Method"), QStringLiteral("Hot-spot range [MPa]"),
                QStringLiteral("Damage"), QStringLiteral("Configuration SHA-256"),
                QStringLiteral("Report")});
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    root->addWidget(table_, 1);

    connect(openButton, &QPushButton::clicked, this, [this] { openSelectedReport(); });
    connect(folderButton, &QPushButton::clicked, this, [this] { openSelectedFolder(); });
    connect(clearButton, &QPushButton::clicked, this, [this] {
        if (QMessageBox::question(this, QStringLiteral("Clear history"),
                                  QStringLiteral("Remove all recorded run history? Reports "
                                                 "already written are not deleted.")) ==
            QMessageBox::Yes) {
            model_->clearHistory();
            refresh();
        }
    });
    connect(model_, &ProjectModel::historyChanged, this, [this] { refresh(); });

    refresh();
}

void HistoryPage::refresh() {
    setupTable(table_,
               {QStringLiteral("Run (UTC)"), QStringLiteral("Assessment"),
                QStringLiteral("Method"), QStringLiteral("Hot-spot range [MPa]"),
                QStringLiteral("Damage"), QStringLiteral("Configuration SHA-256"),
                QStringLiteral("Report")});
    const auto& history = model_->history();
    for (const auto& entry : history) {
        appendTableRow(table_,
                       {relativeTime(entry.timestampUtc), entry.assessmentId,
                        methodName(entry.method.toStdString()),
                        formatNumber(entry.hotSpotRangeMpa, 4),
                        formatScientific(entry.damage, 4),
                        entry.configurationHash,
                        entry.reportPath.isEmpty() ? QStringLiteral("(not generated)")
                                                   : entry.reportPath});
    }
    fitTableRows(table_);
    summary_->setText(
        history.isEmpty()
            ? QStringLiteral("No runs recorded yet.")
            : QStringLiteral("%1 run(s) recorded. History file: %2")
                  .arg(static_cast<int>(history.size()))
                  .arg(QDir(model_->applicationDataDirectory())
                           .filePath(QStringLiteral("history.json"))));
}

void HistoryPage::openSelectedReport() {
    const int row = table_->currentRow();
    const auto& history = model_->history();
    if (row < 0 || row >= history.size()) {
        QMessageBox::information(this, QStringLiteral("Open report"),
                                 QStringLiteral("Select a history entry first."));
        return;
    }
    const QString path = history.at(row).reportPath;
    if (path.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Open report"),
                                 QStringLiteral("No report was generated for this run."));
        return;
    }
    QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}

void HistoryPage::openSelectedFolder() {
    const int row = table_->currentRow();
    const auto& history = model_->history();
    if (row < 0 || row >= history.size()) {
        QMessageBox::information(this, QStringLiteral("Open folder"),
                                 QStringLiteral("Select a history entry first."));
        return;
    }
    const QString path = history.at(row).reportPath;
    if (path.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Open folder"),
                                 QStringLiteral("No report was generated for this run."));
        return;
    }
    QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
}

// ---------------------------------------------------------------------------
// Settings / About
// ---------------------------------------------------------------------------
SettingsPage::SettingsPage(ProjectModel* model, QWidget* parent)
    : PageWidget(model, parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(30, 24, 30, 32);
    root->setSpacing(16);

    auto* header = new PageHeader(
        tr("Settings / About"),
        tr("Application paths, build identity and the scientific scope of this release."),
        this);
    header->setBadge(QStringLiteral("v%1").arg(QString::fromLatin1(kApplicationVersion)),
                     QStringLiteral("info"));
    root->addWidget(header);

    auto* appearance = new SectionPanel(
        tr("Appearance and language"),
        tr("Presentation preferences are separate from engineering values"));
    auto* appearanceForm = makeForm();
    themeSelector_ = new QComboBox;
    themeSelector_->addItems({tr("Light"), tr("Dark")});
    languageSelector_ = new QComboBox;
    languageSelector_->addItems({tr("English"), tr("French")});
    appearanceForm->addRow(QStringLiteral("Theme"), themeSelector_);
    appearanceForm->addRow(QStringLiteral("Language"), languageSelector_);
    reducedMotionToggle_ = new QCheckBox(
        tr("Reduce motion (disable non-essential animations)"));
    appearance->body()->addLayout(appearanceForm);
    appearance->body()->addWidget(reducedMotionToggle_);
    root->addWidget(appearance);

    auto* paths = new SectionPanel(
        QStringLiteral("Paths"),
        QStringLiteral("Default report location and application data"));
    auto* pathForm = makeForm();
    reportDirectory_ = new QLineEdit;
    auto* reportRow = new QWidget;
    auto* reportLayout = new QHBoxLayout(reportRow);
    reportLayout->setContentsMargins(0, 0, 0, 0);
    reportLayout->setSpacing(6);
    reportLayout->addWidget(reportDirectory_, 1);
    auto* browse = new QPushButton(QStringLiteral("Browse..."));
    auto* save = new QPushButton(QStringLiteral("Save"));
    reportLayout->addWidget(browse);
    reportLayout->addWidget(save);
    addFormRow(pathForm, QStringLiteral("Default report directory"), reportRow);
    dataDirectory_ = new QLabel;
    dataDirectory_->setWordWrap(true);
    dataDirectory_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    addFormRow(pathForm, QStringLiteral("Application data"), dataDirectory_);
    plotlyStatus_ = new QLabel;
    plotlyStatus_->setWordWrap(true);
    plotlyStatus_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    addFormRow(pathForm, QStringLiteral("Vendored Plotly.js"), plotlyStatus_);
    paths->body()->addLayout(pathForm);
    auto* openData = new QPushButton(QStringLiteral("Open data folder"));
    paths->body()->addWidget(makeButtonRow({openData}));
    root->addWidget(paths);

    auto* build = new SectionPanel(
        QStringLiteral("Build identity"),
        QStringLiteral("Deterministic software metadata recorded with results"));
    auto* buildForm = makeForm();
    const BuildInfo info = hsa::currentBuildInfo();
    buildForm->addRow(QStringLiteral("Application"),
                      new QLabel(QStringLiteral("%1 %2")
                                     .arg(QString::fromLatin1(kApplicationName),
                                          QString::fromStdString(info.applicationVersion))));
    buildForm->addRow(QStringLiteral("Compiler"),
                      new QLabel(QString::fromStdString(info.compiler)));
    buildForm->addRow(QStringLiteral("Build type"),
                      new QLabel(QString::fromStdString(info.buildType)));
    buildForm->addRow(QStringLiteral("C++ standard"),
                      new QLabel(QString::fromLatin1(kBuildStandard)));
    buildForm->addRow(QStringLiteral("Qt runtime"), new QLabel(QString::fromLatin1(qVersion())));
    buildForm->addRow(QStringLiteral("Operating system"),
                      new QLabel(QSysInfo::prettyProductName()));
    build->body()->addLayout(buildForm);
    root->addWidget(build);

    auto* about = new SectionPanel(
        QStringLiteral("About HSA-UQ"),
        QStringLiteral("Hot-Spot Analysis with Uncertainty Quantification"));
    about->body()->addWidget(makeNote(
        QStringLiteral("HSA-UQ implements IIW type-a welded-plate hot-spot assessment with "
                       "exact linear and quadratic extrapolation weights, a documented "
                       "four-point rainflow count, IIW CA/VA S-N branches, thickness "
                       "correction, Palmgren-Miner damage and deterministic sensitivity "
                       "studies.")));
    about->body()->addWidget(makeNote(
        QStringLiteral("Not implemented and not claimed: general FEA solving, weld-root "
                       "assessment, effective notch stress, multiaxial critical-plane "
                       "analysis, proprietary FEA import, universal design-code support, "
                       "probabilistic damage propagation and experimental validation."),
        QStringLiteral("noteWarn")));
    about->body()->addWidget(makeNote(
        QStringLiteral("License and dependency inventory are shipped with the source "
                       "distribution. Plotly.js is bundled locally for offline reports under "
                       "its own license.")));
    root->addWidget(about);
    root->addStretch();

    connect(browse, &QPushButton::clicked, this, [this] { browseReportDirectory(); });
    connect(save, &QPushButton::clicked, this, [this] { saveReportDirectory(); });
    connect(openData, &QPushButton::clicked, this, [this] {
        QDesktopServices::openUrl(
            QUrl::fromLocalFile(model_->applicationDataDirectory()));
    });
    connect(themeSelector_, &QComboBox::currentTextChanged, this, [](const QString& text) {
        const ThemeMode mode =
            text == QStringLiteral("Dark") ? ThemeMode::Dark : ThemeMode::Light;
        if (mode != currentTheme()) setTheme(mode);
    });
    connect(languageSelector_, &QComboBox::currentTextChanged, this, [](const QString& text) {
        setLanguage(text == tr("French") ? QStringLiteral("fr")
                                                       : QStringLiteral("en"));
    });
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this,
            [this](ThemeMode mode) {
                if (themeSelector_ == nullptr) return;
                const QSignalBlocker blocker(themeSelector_);
                themeSelector_->setCurrentIndex(mode == ThemeMode::Dark ? 1 : 0);
            });

    QSettings settings;
    const bool reduced = settings.value(QStringLiteral("ui/reducedMotion"), false).toBool();
    if (reducedMotionToggle_ != nullptr) {
        reducedMotionToggle_->setChecked(reduced);
        connect(reducedMotionToggle_, &QCheckBox::toggled, this,
                [this](bool enabled) { emit reducedMotionChanged(enabled); });
    }

    connect(model_, &ProjectModel::projectReset, this, [this] { refresh(); });

    refresh();
}

void SettingsPage::refresh() {
    if (themeSelector_ != nullptr) {
        const QSignalBlocker blocker(themeSelector_);
        themeSelector_->setCurrentIndex(currentTheme() == ThemeMode::Dark ? 1 : 0);
    }
    QSettings settings;
    const QString language = settings.value(QStringLiteral("appearance/language"),
                                            QStringLiteral("en")).toString();
    if (languageSelector_) languageSelector_->setCurrentIndex(language == QStringLiteral("fr") ? 1 : 0);
    reportDirectory_->setText(model_->defaultReportDirectory());
    dataDirectory_->setText(model_->applicationDataDirectory());
    const QString plotly = model_->bundledPlotlyPath();
    if (plotly.isEmpty()) {
        setNoteStyle(plotlyStatus_,
                     QStringLiteral("Unavailable: the vendored Plotly.js resource could not be "
                                    "extracted."),
                     QStringLiteral("noteWarn"));
    } else {
        setNoteStyle(plotlyStatus_,
                     QStringLiteral("Available: %1 (%2 bytes, embedded locally, no CDN)")
                         .arg(plotly)
                         .arg(QFileInfo(plotly).size()),
                     QStringLiteral("noteOk"));
    }
}

void SettingsPage::browseReportDirectory() {
    const QString directory = QFileDialog::getExistingDirectory(
        this, QStringLiteral("Choose default report directory"),
        reportDirectory_->text());
    if (!directory.isEmpty()) reportDirectory_->setText(directory);
}

void SettingsPage::saveReportDirectory() {
    const QString directory = reportDirectory_->text().trimmed();
    if (directory.isEmpty()) return;
    model_->setDefaultReportDirectory(directory);
    setNoteStyle(plotlyStatus_, QStringLiteral("Default report directory saved."),
                 QStringLiteral("noteOk"));
}

// ---------------------------------------------------------------------------
// FEAPage
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Classroom Demonstration results
// ---------------------------------------------------------------------------
DemoResultsPage::DemoResultsPage(ProjectModel* model, QWidget* parent)
    : PageWidget(model, parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(30, 24, 30, 32);
    root->setSpacing(16);

    auto* header = new PageHeader(
        QStringLiteral("Classroom Demonstration"),
        QStringLiteral("One click runs the real HSA-UQ engine four times on a deterministic "
                       "analytical field: linear/quadratic extrapolation crossed with VA/CA."),
        this);
    header->setBadge(QStringLiteral("SYNTHETIC ANALYTICAL"), QStringLiteral("synthetic"));
    runButton_ = primaryButton(QStringLiteral("RUN DEMO"), this);
    reportButton_ = new QPushButton(QStringLiteral("Open report"), this);
    folderButton_ = new QPushButton(QStringLiteral("Open report folder"), this);
    resetButton_ = new QPushButton(QStringLiteral("Reset demo"), this);
    header->actions()->addWidget(reportButton_);
    header->actions()->addWidget(folderButton_);
    header->actions()->addWidget(resetButton_);
    header->actions()->addWidget(runButton_);
    root->addWidget(header);

    auto* banner = makeNote(
        QStringLiteral("SYNTHETIC ANALYTICAL DEMONSTRATION - NOT FEA OR EXPERIMENTAL DATA. "
                       "The stress field is generated from a closed-form formula. No mesh, "
                       "convergence study, contour plot or experimental measurement is "
                       "presented."),
        QStringLiteral("noteCritical"));
    banner->setTextFormat(Qt::PlainText);
    root->addWidget(banner);

    status_ = makeNote(QStringLiteral("No classroom demonstration has been run in this session."));
    status_->setWordWrap(true);
    root->addWidget(status_);

    bodyWidget_ = new QWidget;
    body_ = new QVBoxLayout(bodyWidget_);
    body_->setContentsMargins(0, 0, 0, 0);
    body_->setSpacing(14);
    root->addWidget(bodyWidget_, 1);

    root->addWidget(makeNote(
        QStringLiteral("The demonstration workspace lives under the application's local data "
                       "folder. It never overwrites a user project or dataset. Re-running "
                       "rebuilds only the known ClassroomDemo subdirectories.")));

    connect(runButton_, &QPushButton::clicked, this, [this] { runDemo(); });
    connect(reportButton_, &QPushButton::clicked, this, [this] {
        const auto* demo = model_->classroomDemo();
        if (demo != nullptr) {
            QDesktopServices::openUrl(QUrl::fromLocalFile(toQString(demo->reportPath)));
        }
    });
    connect(folderButton_, &QPushButton::clicked, this, [this] {
        const auto* demo = model_->classroomDemo();
        if (demo != nullptr) {
            QDesktopServices::openUrl(
                QUrl::fromLocalFile(toQString(demo->reportsDirectory)));
        }
    });
    connect(resetButton_, &QPushButton::clicked, this, [this] {
        const auto answer = QMessageBox::question(
            this, QStringLiteral("Reset classroom demonstration"),
            QStringLiteral("Remove the isolated ClassroomDemo workspace and its reports? "
                           "User projects and datasets are not affected."));
        if (answer == QMessageBox::Yes) model_->resetClassroomDemo();
    });
    connect(model_, &ProjectModel::classroomDemoCompleted, this, [this] { refresh(); });
    connect(model_, &ProjectModel::classroomDemoReset, this, [this] { refresh(); });

    refresh();
}

void DemoResultsPage::refresh() {
    const auto* demo = model_->classroomDemo();
    const bool hasDemo = demo != nullptr;
    reportButton_->setEnabled(hasDemo);
    folderButton_->setEnabled(hasDemo);
    resetButton_->setEnabled(hasDemo);
    if (!hasDemo) {
        setNoteStyle(status_,
                     QStringLiteral("No classroom demonstration has been run in this session. "
                                    "Workspace: %1")
                         .arg(model_->demoWorkspaceDirectory()),
                     QStringLiteral("note"));
    } else {
        setNoteStyle(
            status_,
            QStringLiteral("Completed %1 UTC | %2/%3 validation checks passed | workspace %4")
                .arg(QString::fromStdString(demo->generatedUtc))
                .arg(demo->validation.passed)
                .arg(demo->validation.passed + demo->validation.failed)
                .arg(toQString(demo->workspaceRoot)),
            demo->validation.allPassed() ? QStringLiteral("noteOk")
                                         : QStringLiteral("noteWarn"));
    }
    rebuild();
}

void DemoResultsPage::runDemo() {
    runButton_->setEnabled(false);
    setNoteStyle(status_,
                 QStringLiteral("Running the real engine for four scenarios. This is a local, "
                                "deterministic computation."),
                 QStringLiteral("note"));
    QApplication::setOverrideCursor(Qt::WaitCursor);
    QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
    QString error;
    const bool ok = model_->runClassroomDemo(&error);
    QApplication::restoreOverrideCursor();
    runButton_->setEnabled(true);
    if (!ok) {
        setNoteStyle(status_,
                     QStringLiteral("Classroom demonstration failed: %1").arg(error),
                     QStringLiteral("noteWarn"));
        QMessageBox::warning(this, QStringLiteral("Classroom demonstration"),
                             error.isEmpty() ? QStringLiteral("Run failed.") : error);
        refresh();
        return;
    }
    refresh();
}

void DemoResultsPage::rebuild() {
    clearLayout(body_);
    const auto* demo = model_->classroomDemo();
    if (demo == nullptr) {
        buildEmptyState(body_);
        return;
    }

    auto* tabs = new QTabWidget(bodyWidget_);
    buildOverviewTab(tabs);
    buildHistoryTab(tabs);
    buildExtrapolationTab(tabs);
    buildRainflowTab(tabs);
    buildSnTab(tabs);
    buildDamageTab(tabs);
    buildThicknessTab(tabs);
    buildRobustnessTab(tabs);
    buildAuditTab(tabs);
    body_->addWidget(tabs, 1);

    body_->addWidget(makeNote(
        QStringLiteral("FEA mesh study results are displayed below once the demonstration "
                       "has run with an available CalculiX solver."),
        QStringLiteral("noteInfo")));

    // Show real FEA results from the manifest if available
    if (demo->manifestPath.has_parent_path()) {
        std::ifstream manifestFile(demo->manifestPath);
        if (manifestFile.good()) {
            nlohmann::ordered_json manifest;
            manifestFile >> manifest;
            auto feaIt = manifest.find("fea_mesh_study");
            if (feaIt != manifest.end() && feaIt->contains("status")) {
                const auto& status = feaIt->value("status", std::string{});
                if (status == "completed") {
                    auto* feaPanel = new SectionPanel(
                        QStringLiteral("FEA Mesh Study - Real Solver Results"));
                    feaPanel->body()->addWidget(makeNote(
                        QString::fromStdString(
                            "CalculiX " + feaIt->value("solver", std::string{"?"}) +
                            " v" + feaIt->value("solver_version", std::string{"?"}) +
                            " | Mesh: " + std::to_string(feaIt->value("element_count", 0)) +
                            " elements, " + std::to_string(feaIt->value("node_count", 0)) +
                            " nodes"),
                        QStringLiteral("noteOk")));
                    if (feaIt->contains("von_mises_max_mpa")) {
                        feaPanel->body()->addWidget(makeNote(
                            QString::fromStdString(
                                "Max von Mises stress: " +
                                std::to_string(feaIt->value("von_mises_max_mpa", 0.0)) +
                                " MPa | Max displacement: " +
                                std::to_string(feaIt->value("max_displacement_mm", 0.0)) +
                                " mm"),
                            QStringLiteral("noteInfo")));
                    }
                    auto* viewBtn = primaryButton(QStringLiteral("View 3D Results"));
                    auto frdPath = feaIt->value("frd_file", std::string{});
                    if (!frdPath.empty()) {
                        connect(viewBtn, &QPushButton::clicked, this, [frdPath] {
                            MeshViewerDialog dlg(QString::fromStdString(frdPath));
                            dlg.exec();
                        });
                    }
                    feaPanel->body()->addWidget(makeButtonRow({viewBtn}));
                    body_->addWidget(feaPanel);
                } else {
                    body_->addWidget(makeNote(
                        QString::fromStdString(
                            "FEA mesh study: " + feaIt->value("note", std::string{"no results"})),
                        QStringLiteral("noteWarn")));
                }
            }
        }
    }
}

void DemoResultsPage::buildEmptyState(QVBoxLayout* layout) {
    auto* panel = new SectionPanel(
        QStringLiteral("Run the demonstration"),
        QStringLiteral("No fabricated output is shown before the engine has run."));
    panel->body()->addWidget(makeNote(
        QStringLiteral("Press RUN DEMO. The application generates a deterministic analytical "
                       "dataset, executes four real assessments, validates the closed-form "
                       "expectations, writes an offline HTML report and records SHA-256 audit "
                       "hashes.")));
    auto* run = primaryButton(QStringLiteral("RUN DEMO"));
    connect(run, &QPushButton::clicked, this, [this] { runDemo(); });
    panel->body()->addWidget(makeButtonRow({run}));
    panel->body()->addWidget(new QLabel(QStringLiteral("Workspace: %1")
                                            .arg(model_->demoWorkspaceDirectory())));
    layout->addWidget(panel);
    layout->addStretch();
}

void DemoResultsPage::buildOverviewTab(QTabWidget* tabs) {
    const auto* demo = model_->classroomDemo();
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(14);

    const auto* linearVA = demo->linearVA();
    const auto* quadraticVA = demo->quadraticVA();
    auto damageOf = [](const DemoScenarioResult* scenario) {
        return scenario == nullptr || scenario->result.primary() == nullptr
                   ? 0.0
                   : scenario->result.primary()->pipeline.damage.total_damage;
    };
    auto rangeOf = [](const DemoScenarioResult* scenario) {
        return scenario == nullptr || scenario->result.primary() == nullptr
                   ? 0.0
                   : scenario->result.primary()->pipeline.hot_spot_range_corrected_mpa;
    };

    auto* checks = new MetricCard;
    checks->setData(QStringLiteral("Validation checks"),
                    QStringLiteral("%1 / %2")
                        .arg(demo->validation.passed)
                        .arg(demo->validation.passed + demo->validation.failed),
                    QStringLiteral("analytical expectations"),
                    demo->validation.allPassed() ? QStringLiteral("ok")
                                                 : QStringLiteral("critical"));
    auto* linearCard = new MetricCard;
    linearCard->setData(QStringLiteral("Linear hot-spot range"),
                        formatNumber(rangeOf(linearVA), 4), QStringLiteral("MPa corrected"));
    auto* quadraticCard = new MetricCard;
    quadraticCard->setData(QStringLiteral("Quadratic hot-spot range"),
                           formatNumber(rangeOf(quadraticVA), 4), QStringLiteral("MPa corrected"));
    auto* damageCard = new MetricCard;
    damageCard->setData(QStringLiteral("VA damage (linear / quadratic)"),
                        QStringLiteral("%1 / %2")
                            .arg(formatScientific(damageOf(linearVA), 3),
                                 formatScientific(damageOf(quadraticVA), 3)),
                        QStringLiteral("Miner index"));
    layout->addWidget(makeMetricRow({checks, linearCard, quadraticCard, damageCard}));

    auto* scenarios = new SectionPanel(
        QStringLiteral("Four real engine runs"),
        QStringLiteral("The same synthetic history is assessed with linear and quadratic IIW "
                       "extrapolation under VA and CA S-N conventions."));
    auto* table = new QTableWidget;
    setupTable(table, {QStringLiteral("Scenario"), QStringLiteral("Method"),
                       QStringLiteral("Convention"), QStringLiteral("Range uncorrected [MPa]"),
                       QStringLiteral("Thickness factor"), QStringLiteral("Range corrected [MPa]"),
                       QStringLiteral("Cycles"), QStringLiteral("Damage D")});
    for (const auto& scenario : demo->scenarios) {
        const auto* primary = scenario.result.primary();
        if (primary == nullptr) continue;
        appendTableRow(table,
                       {QString::fromStdString(scenario.title),
                        methodName(scenario.configuration.extrapolation.method),
                        QString::fromStdString(toString(scenario.configuration.sn.convention)),
                        formatNumber(primary->pipeline.hot_spot_range_uncorrected_mpa, 4),
                        formatNumber(primary->pipeline.thickness_factor, 6),
                        formatNumber(primary->pipeline.hot_spot_range_corrected_mpa, 4),
                        formatNumber(primary->pipeline.histogram.total_cycles, 2),
                        formatScientific(primary->pipeline.damage.total_damage, 4)});
    }
    fitTableRows(table);
    scenarios->body()->addWidget(table);
    layout->addWidget(scenarios);

    auto* validation = new SectionPanel(
        QStringLiteral("Validation against analytical expectations"),
        QStringLiteral("Every result is checked against a closed-form expectation."));
    auto* checksTable = new QTableWidget;
    setupTable(checksTable, {QStringLiteral("Status"), QStringLiteral("Check"),
                             QStringLiteral("Expected"), QStringLiteral("Actual")});
    for (const auto& check : demo->validation.checks) {
        appendTableRow(checksTable,
                       {check.passed ? QStringLiteral("PASS") : QStringLiteral("FAIL"),
                        QString::fromStdString(check.id),
                        QString::fromStdString(check.expected),
                        QString::fromStdString(check.actual)});
    }
    fitTableRows(checksTable);
    validation->body()->addWidget(checksTable);
    layout->addWidget(validation);

    auto* fea = new SectionPanel(QStringLiteral("FEA mesh study"));

    bool feaResultsShown = false;
    if (demo->manifestPath.has_parent_path()) {
        std::ifstream manifestFile(demo->manifestPath);
        if (manifestFile.good()) {
            nlohmann::ordered_json manifest;
            manifestFile >> manifest;
            auto feaIt = manifest.find("fea_mesh_study");
            if (feaIt != manifest.end() && feaIt->contains("status")) {
                const auto& status = feaIt->value("status", std::string{});
                if (status == "completed") {
                    fea->body()->addWidget(makeNote(
                        QString::fromStdString(
                            "CalculiX " + feaIt->value("solver_version", std::string{"?"}) +
                            " | " + std::to_string(feaIt->value("element_count", 0)) +
                            " elements | VM stress: " +
                            std::to_string(feaIt->value("von_mises_max_mpa", 0.0)) +
                            " MPa"),
                        QStringLiteral("noteOk")));
                    feaResultsShown = true;
                }
            }
        }
    }
    if (!feaResultsShown) {
        fea->body()->addWidget(makeNote(
            QStringLiteral("Run the demonstration to generate real FEA mesh study results "
                           "(requires Gmsh + CalculiX)."),
            QStringLiteral("noteInfo")));
    }
    layout->addWidget(fea);

    layout->addStretch();
    tabs->addTab(page, QStringLiteral("Overview"));
}

void DemoResultsPage::buildHistoryTab(QTabWidget* tabs) {
    const auto* demo = model_->classroomDemo();
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(14);

    auto* surface = new PlotWidget(page);
    surface->setTitle(QStringLiteral("Surface stress at the four reference locations"));
    surface->setAxisTitles(QStringLiteral("Time [s]"), QStringLiteral("Surface stress [MPa]"));
    QVector<PlotSeries> surfaceSeries;
    const QVector<QColor> colors{hsa::gui::palette().navy, hsa::gui::palette().teal,
                                 hsa::gui::palette().amber, QColor(QStringLiteral("#8e4a8e"))};
    int index = 0;
    for (const auto& column : demo->dataset.columns()) {
        surfaceSeries.push_back(seriesFromValues(
            QStringLiteral("x/t = %1").arg(QString::number(column.ratio_to_thickness, 'g', 3)),
            demo->dataset.time(), column.values_mpa, colors.at(index % colors.size())));
        ++index;
    }
    surface->setSeries(surfaceSeries);
    layout->addWidget(surface, 1);

    auto* hotspot = new PlotWidget(page);
    hotspot->setTitle(QStringLiteral("Corrected hot-spot histories"));
    hotspot->setAxisTitles(QStringLiteral("Time [s]"),
                           QStringLiteral("Hot-spot stress [MPa]"));
    QVector<PlotSeries> hotspotSeries;
    if (const auto* linear = demo->linearVA(); linear != nullptr && linear->result.primary() != nullptr) {
        hotspotSeries.push_back(seriesFromValues(
            QStringLiteral("Linear extrapolation (VA and CA)"), demo->dataset.time(),
            linear->result.primary()->pipeline.hot_spot_corrected_mpa,
            hsa::gui::palette().navy));
    }
    if (const auto* quadratic = demo->quadraticVA();
        quadratic != nullptr && quadratic->result.primary() != nullptr) {
        hotspotSeries.push_back(seriesFromValues(
            QStringLiteral("Quadratic extrapolation (VA and CA)"), demo->dataset.time(),
            quadratic->result.primary()->pipeline.hot_spot_corrected_mpa,
            hsa::gui::palette().teal));
    }
    hotspot->setSeries(hotspotSeries);
    layout->addWidget(hotspot, 1);

    layout->addWidget(makeNote(
        QStringLiteral("These are interpolated analytical values from the generated formula. "
                       "They are not measured or finite-element stresses.")));
    tabs->addTab(page, QStringLiteral("Stress histories"));
}

void DemoResultsPage::buildExtrapolationTab(QTabWidget* tabs) {
    const auto* demo = model_->classroomDemo();
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(14);

    auto* plot = new PlotWidget(page);
    plot->setTitle(QStringLiteral("Reference stresses at the time of maximum"));
    plot->setAxisTitles(QStringLiteral("Reference distance x/t"),
                        QStringLiteral("Surface stress [MPa]"));
    QVector<PlotSeries> series;
    auto addScenario = [&](const DemoScenarioResult* scenario, const QString& name,
                           const QColor& color) {
        if (scenario == nullptr || scenario->result.primary() == nullptr) return;
        const auto& pipeline = scenario->result.primary()->pipeline;
        PlotSeries points;
        points.name = name;
        points.color = color;
        points.drawPoints = true;
        for (std::size_t i = 0;
             i < pipeline.reference_ratios.size() &&
             i < pipeline.reference_stress_at_max_mpa.size();
             ++i) {
            points.x.push_back(pipeline.reference_ratios[i]);
            points.y.push_back(pipeline.reference_stress_at_max_mpa[i]);
        }
        series.push_back(points);
    };
    addScenario(demo->linearVA(), QStringLiteral("Linear reference points"),
                hsa::gui::palette().navy);
    addScenario(demo->quadraticVA(), QStringLiteral("Quadratic reference points"),
                hsa::gui::palette().teal);
    plot->setSeries(series);
    layout->addWidget(plot, 1);

    auto* table = new QTableWidget;
    setupTable(table, {QStringLiteral("Scenario"), QStringLiteral("Reference x/t"),
                       QStringLiteral("Weights"), QStringLiteral("Nominal IIW"),
                       QStringLiteral("Uncorrected range [MPa]")});
    for (const auto& scenario : demo->scenarios) {
        const auto* primary = scenario.result.primary();
        if (primary == nullptr) continue;
        QStringList ratios;
        QStringList weights;
        for (std::size_t i = 0; i < primary->pipeline.weights.ratios.size(); ++i) {
            ratios << QString::number(primary->pipeline.weights.ratios[i], 'g', 4);
            weights << QString::number(primary->pipeline.weights.weights[i], 'g', 6);
        }
        appendTableRow(table,
                       {QString::fromStdString(scenario.title),
                        ratios.join(QStringLiteral(", ")),
                        weights.join(QStringLiteral(", ")),
                        primary->pipeline.weights.nominal_configuration ? QStringLiteral("yes")
                                                                        : QStringLiteral("no"),
                        formatNumber(primary->pipeline.hot_spot_range_uncorrected_mpa, 5)});
    }
    fitTableRows(table);
    layout->addWidget(table);
    layout->addWidget(makeNote(
        QStringLiteral("Extrapolation is evaluated at the weld toe (x/t = 0). The synthetic "
                       "quadratic field makes both methods recover a closed-form range: 81 MPa "
                       "linear and 90 MPa quadratic.")));
    tabs->addTab(page, QStringLiteral("Extrapolation"));
}

void DemoResultsPage::buildRainflowTab(QTabWidget* tabs) {
    const auto* demo = model_->classroomDemo();
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(14);

    auto* plot = new PlotWidget(page);
    plot->setTitle(QStringLiteral("Rainflow range histogram"));
    plot->setAxisTitles(QStringLiteral("Stress range [MPa]"), QStringLiteral("Cycles"));
    QVector<PlotSeries> series;
    const QVector<QColor> colors{hsa::gui::palette().navy, hsa::gui::palette().teal,
                                 hsa::gui::palette().amber, QColor(QStringLiteral("#8e4a8e"))};
    int index = 0;
    for (const auto& scenario : demo->scenarios) {
        const auto* primary = scenario.result.primary();
        if (primary == nullptr) continue;
        PlotSeries bins;
        bins.name = QString::fromStdString(scenario.title);
        bins.color = colors.at(index % colors.size());
        bins.drawPoints = true;
        for (const auto& bin : primary->pipeline.histogram.bins) {
            bins.x.push_back(bin.range_mpa);
            bins.y.push_back(bin.cycles);
        }
        series.push_back(bins);
        ++index;
    }
    plot->setSeries(series);
    layout->addWidget(plot, 1);

    auto* table = new QTableWidget;
    setupTable(table, {QStringLiteral("Scenario"), QStringLiteral("Below cut-off"),
                       QStringLiteral("Cut-off to knee"), QStringLiteral("Above knee"),
                       QStringLiteral("Full"), QStringLiteral("Half"),
                       QStringLiteral("Total")});
    for (const auto& scenario : demo->scenarios) {
        const auto* primary = scenario.result.primary();
        if (primary == nullptr) continue;
        const auto& histogram = primary->pipeline.histogram;
        double below = 0.0;
        double middle = 0.0;
        double above = 0.0;
        for (const auto& bin : histogram.bins) {
            if (bin.range_mpa < scenario.cutOffStressMpa) {
                below += bin.cycles;
            } else if (bin.range_mpa < scenario.kneeStressMpa) {
                middle += bin.cycles;
            } else {
                above += bin.cycles;
            }
        }
        appendTableRow(table,
                       {QString::fromStdString(scenario.title), formatNumber(below, 2),
                        formatNumber(middle, 2), formatNumber(above, 2),
                        QString::number(static_cast<qlonglong>(histogram.full_cycle_count)),
                        QString::number(static_cast<qlonglong>(histogram.half_cycle_count)),
                        formatNumber(histogram.total_cycles, 2)});
    }
    fitTableRows(table);
    layout->addWidget(table);
    layout->addWidget(makeNote(
        QStringLiteral("Appendix A reversal sequence [0, 5, -3, 4, -3, 6, 0] reproduces one "
                       "full cycle of range 7 MPa and four residual half-cycles of range 5, 8, "
                       "9 and 6 MPa. VA cut-off = %1 MPa; S-N knee = %2 MPa.")
                          .arg(formatNumber(demo->cutOffStressMpa(), 4),
                               formatNumber(demo->kneeStressMpa(), 4))));
    tabs->addTab(page, QStringLiteral("Rainflow"));
}

void DemoResultsPage::buildSnTab(QTabWidget* tabs) {
    const auto* demo = model_->classroomDemo();
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(14);

    auto* plot = new PlotWidget(page);
    plot->setTitle(QStringLiteral("S-N curves (VA primary and secondary branches)"));
    plot->setAxisTitles(QStringLiteral("Stress range [MPa]"),
                        QStringLiteral("Cycles to failure N"));
    QVector<PlotSeries> series;
    const auto* reference = demo->linearVA();
    if (reference != nullptr) {
        SNCurve curve(reference->configuration.sn);
        PlotSeries primary;
        primary.name = QStringLiteral("VA primary branch");
        primary.color = hsa::gui::palette().navy;
        PlotSeries secondary;
        secondary.name = QStringLiteral("VA secondary branch");
        secondary.color = hsa::gui::palette().teal;
        secondary.dashed = true;
        const double lower = std::max(1.0, curve.cutOffStressMpa() * 0.9);
        const double upper = 200.0;
        for (int step = 0; step <= 260; ++step) {
            const double fraction = static_cast<double>(step) / 260.0;
            const double range = lower * std::pow(upper / lower, fraction);
            const auto life = curve.evaluate(range);
            if (!life.contributes) continue;
            if (life.branch == SNBranch::Secondary) {
                secondary.x.push_back(range);
                secondary.y.push_back(life.cycles_to_failure);
            } else {
                primary.x.push_back(range);
                primary.y.push_back(life.cycles_to_failure);
            }
        }
        series.push_back(primary);
        series.push_back(secondary);
    }
    plot->setSeries(series);
    layout->addWidget(plot, 1);

    layout->addWidget(makeNote(
        QStringLiteral("FAT 90 MPa, m1 = 3, m2 = 5, NC = 2e6, Nknee = 1e7, Ncut = 1e8. "
                       "CA uses only the primary branch and treats ranges below the knee as "
                       "non-damaging, so CA damage is lower than VA damage for the same "
                       "history.")));
    tabs->addTab(page, QStringLiteral("S-N curves"));
}

void DemoResultsPage::buildDamageTab(QTabWidget* tabs) {
    const auto* demo = model_->classroomDemo();
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(14);

    auto* totals = new QTableWidget;
    setupTable(totals, {QStringLiteral("Scenario"), QStringLiteral("Total cycles"),
                        QStringLiteral("Below cut-off"), QStringLiteral("Miner damage D"),
                        QStringLiteral("Critical (D >= 1)")});
    for (const auto& scenario : demo->scenarios) {
        const auto* primary = scenario.result.primary();
        if (primary == nullptr) continue;
        appendTableRow(totals,
                       {QString::fromStdString(scenario.title),
                        formatNumber(primary->pipeline.histogram.total_cycles, 2),
                        formatNumber(primary->pipeline.damage.cycles_below_cutoff, 2),
                        formatScientific(primary->pipeline.damage.total_damage, 5),
                        primary->pipeline.damage.critical ? QStringLiteral("yes")
                                                          : QStringLiteral("no")});
    }
    fitTableRows(totals);
    layout->addWidget(totals);

    const auto* linearVA = demo->linearVA();
    if (linearVA != nullptr && linearVA->result.primary() != nullptr) {
        auto* bins = new SectionPanel(
            QStringLiteral("Linear + VA bin contributions"),
            QStringLiteral("Each row is a counted bin; n/N is summed to the total damage."));
        auto* table = new QTableWidget;
        setupTable(table, {QStringLiteral("Range [MPa]"), QStringLiteral("Mean [MPa]"),
                           QStringLiteral("Cycles"), QStringLiteral("N at range"),
                           QStringLiteral("n/N"), QStringLiteral("S-N branch")});
        for (const auto& contribution :
             linearVA->result.primary()->pipeline.damage.per_bin) {
            appendTableRow(
                table,
                {formatNumber(contribution.range_mpa, 4),
                 formatNumber(contribution.mean_mpa, 4),
                 formatNumber(contribution.cycles, 2),
                 contribution.contributes ? formatScientific(contribution.fatigue_life, 5)
                                          : QStringLiteral("not damaging"),
                 formatScientific(contribution.contribution, 6),
                 QString::fromStdString(contribution.branch)});
        }
        fitTableRows(table);
        bins->body()->addWidget(table);
        layout->addWidget(bins);
    }
    layout->addWidget(makeNote(
        QStringLiteral("D >= 1 is a codified design index, not a universal physical failure "
                       "threshold. Miner's rule is a linear damage accumulation model.")));
    tabs->addTab(page, QStringLiteral("Miner damage"));
}

void DemoResultsPage::buildThicknessTab(QTabWidget* tabs) {
    const auto* demo = model_->classroomDemo();
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(14);

    const auto& config = demo->scenarios.front().configuration;
    const double expected =
        std::pow(config.thickness_correction.t_ref_mm / config.geometry.plate_thickness_mm,
                 config.thickness_correction.n_t);
    layout->addWidget(makeNote(
        QStringLiteral("Correction: sigma_corrected = sigma_uncorrected * "
                       "(t_ref/t)^n_t. With t_ref = %1 mm, t = %2 mm and n_t = %3, the factor "
                       "is %4.")
            .arg(formatNumber(config.thickness_correction.t_ref_mm, 3),
                 formatNumber(config.geometry.plate_thickness_mm, 3),
                 formatNumber(config.thickness_correction.n_t, 3),
                 formatNumber(expected, 12))));

    auto* table = new QTableWidget;
    setupTable(table, {QStringLiteral("Scenario"), QStringLiteral("Uncorrected range [MPa]"),
                       QStringLiteral("Thickness factor"),
                       QStringLiteral("Corrected range [MPa]")});
    for (const auto& scenario : demo->scenarios) {
        const auto* primary = scenario.result.primary();
        if (primary == nullptr) continue;
        appendTableRow(table,
                       {QString::fromStdString(scenario.title),
                        formatNumber(primary->pipeline.hot_spot_range_uncorrected_mpa, 5),
                        formatNumber(primary->pipeline.thickness_factor, 12),
                        formatNumber(primary->pipeline.hot_spot_range_corrected_mpa, 5)});
    }
    fitTableRows(table);
    layout->addWidget(table);
    layout->addWidget(makeNote(
        QStringLiteral("The thickness correction is a codified stress-scaling rule. It does not "
                       "change the rainflow count or add a size-effect uncertainty model.")));
    layout->addStretch();
    tabs->addTab(page, QStringLiteral("Thickness"));
}

void DemoResultsPage::buildRobustnessTab(QTabWidget* tabs) {
    const auto* demo = model_->classroomDemo();
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(14);

    auto* table = new QTableWidget;
    setupTable(table, {QStringLiteral("Scenario"), QStringLiteral("Samples"),
                       QStringLiteral("Damage min"), QStringLiteral("Damage max"),
                       QStringLiteral("Stress range min [MPa]"),
                       QStringLiteral("Stress range max [MPa]"),
                       QStringLiteral("Stress contained"), QStringLiteral("Damage contained")});
    for (const auto& scenario : demo->scenarios) {
        if (scenario.result.robustness.empty()) {
            appendTableRow(table, {QString::fromStdString(scenario.title),
                                   QStringLiteral("unavailable")});
            continue;
        }
        const auto& study = scenario.result.robustness.front();
        appendTableRow(
            table,
            {QString::fromStdString(scenario.title),
             QString::number(static_cast<qlonglong>(study.samples.size())),
             formatScientific(study.sampled_damage_min, 5),
             formatScientific(study.sampled_damage_max, 5),
             formatNumber(study.sampled_stress_range_min, 3),
             formatNumber(study.sampled_stress_range_max, 3),
             study.stress_containment_ok ? QStringLiteral("yes") : QStringLiteral("no"),
             study.damage_containment_ok ? QStringLiteral("yes") : QStringLiteral("no")});
    }
    fitTableRows(table);
    layout->addWidget(table);
    layout->addWidget(makeNote(
        QStringLiteral("Sampled deterministic sensitivity on a reference-distance grid. These "
                       "are not rigorous interval bounds and not probabilistic uncertainty "
                       "propagation. A 'no' containment flag is reported rather than hidden; "
                       "nonlinear Lagrange weights can move the quadratic stress range outside "
                       "the nominal range."),
        QStringLiteral("noteWarn")));
    layout->addStretch();
    tabs->addTab(page, QStringLiteral("Robustness"));
}

void DemoResultsPage::buildAuditTab(QTabWidget* tabs) {
    const auto* demo = model_->classroomDemo();
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(14);

    auto* summary = new SectionPanel(
        QStringLiteral("Provenance"),
        QStringLiteral("Hashes and paths recorded with the demonstration"));
    auto* grid = new QGridLayout;
    grid->setHorizontalSpacing(18);
    grid->setVerticalSpacing(7);
    int row = 0;
    auto addRow = [&](const QString& key, const QString& value) {
        auto* keyLabel = new QLabel(QStringLiteral("<b>%1</b>").arg(key.toHtmlEscaped()));
        keyLabel->setTextFormat(Qt::RichText);
        grid->addWidget(keyLabel, row, 0, Qt::AlignRight | Qt::AlignTop);
        auto* valueLabel = new QLabel(value);
        valueLabel->setWordWrap(true);
        valueLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        grid->addWidget(valueLabel, row, 1);
        ++row;
    };
    addRow(QStringLiteral("Generated (UTC)"), QString::fromStdString(demo->generatedUtc));
    addRow(QStringLiteral("Software"), QStringLiteral("%1 (%2, %3)")
                                           .arg(QString::fromStdString(demo->softwareVersion),
                                                QString::fromStdString(demo->compiler),
                                                QString::fromStdString(demo->buildType)));
    addRow(QStringLiteral("Workspace"), toQString(demo->workspaceRoot));
    addRow(QStringLiteral("Dataset"), toQString(demo->datasetPath));
    addRow(QStringLiteral("Dataset SHA-256"), QString::fromStdString(demo->datasetSha256));
    addRow(QStringLiteral("Report"), toQString(demo->reportPath));
    addRow(QStringLiteral("Report SHA-256"), QString::fromStdString(demo->reportSha256));
    addRow(QStringLiteral("Manifest"), toQString(demo->manifestPath));
    addRow(QStringLiteral("Manifest SHA-256"), QString::fromStdString(demo->manifestSha256));
    addRow(QStringLiteral("Validation document"), toQString(demo->validationPath));
    summary->body()->addLayout(grid);
    layout->addWidget(summary);

    auto* runs = new SectionPanel(QStringLiteral("Per-run audit"));
    auto* table = new QTableWidget;
    setupTable(table, {QStringLiteral("Scenario"), QStringLiteral("Run directory"),
                       QStringLiteral("Configuration SHA-256"), QStringLiteral("Results SHA-256"),
                       QStringLiteral("Audit SHA-256")});
    for (const auto& scenario : demo->scenarios) {
        appendTableRow(table,
                       {QString::fromStdString(scenario.title),
                        toQString(scenario.runDirectory),
                        QString::fromStdString(scenario.configurationSha256),
                        QString::fromStdString(scenario.resultsSha256),
                        QString::fromStdString(scenario.deterministicAuditSha256)});
    }
    fitTableRows(table);
    runs->body()->addWidget(table);
    layout->addWidget(runs);
    layout->addWidget(makeNote(
        QStringLiteral("Re-running from the same binary reproduces the dataset, results and "
                       "deterministic audit records. Only the volatile audit record adds clock "
                       "and host information.")));
    tabs->addTab(page, QStringLiteral("Audit and provenance"));
}

FEAPage::FEAPage(ProjectModel* model, QWidget* parent)
    : PageWidget(model, parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(16);

    auto* title = new QLabel(
        QCoreApplication::translate("MainWindow", "Finite-Element Integration"),
        this);
    title->setObjectName(QStringLiteral("pageTitle"));
    layout->addWidget(title);

    auto* subtitle = new QLabel(
        QCoreApplication::translate("MainWindow",
                                    "Locally refined CalculiX analysis, live solver output, "
                                    "and fatigue assessment."),
        this);
    subtitle->setObjectName(QStringLiteral("pageSubtitle"));
    layout->addWidget(subtitle);

    // Solver status group
    auto* statusGroup = new QFrame(this);
    statusGroup->setObjectName(QStringLiteral("panel"));
    auto* statusLayout = new QGridLayout(statusGroup);
    statusLayout->setContentsMargins(16, 16, 16, 16);
    statusLayout->setSpacing(8);

    auto* solverLabel = new QLabel(
        QCoreApplication::translate("MainWindow", "CalculiX solver:"), this);
    solverStatus_ = new QLabel(this);
    solverVersion_ = new QLabel(this);
    auto* mesherLabel = new QLabel(
        QCoreApplication::translate("MainWindow", "Gmsh mesher:"), this);
    mesherStatus_ = new QLabel(this);
    auto* runtimeLabel = new QLabel(
        QCoreApplication::translate("MainWindow", "Workflow runtime:"), this);
    workflowRuntime_ = new QLabel(this);

    statusLayout->addWidget(solverLabel, 0, 0);
    statusLayout->addWidget(solverStatus_, 0, 1);
    statusLayout->addWidget(new QLabel(
                                QCoreApplication::translate("MainWindow", "Version:"),
                                this),
                            1, 0);
    statusLayout->addWidget(solverVersion_, 1, 1);
    statusLayout->addWidget(mesherLabel, 2, 0);
    statusLayout->addWidget(mesherStatus_, 2, 1);
    statusLayout->addWidget(runtimeLabel, 3, 0);
    statusLayout->addWidget(workflowRuntime_, 3, 1);
    layout->addWidget(statusGroup);

    auto* controls = new QHBoxLayout;
    weldModel_ = new QComboBox(this);
    weldModel_->addItem(
        QCoreApplication::translate("MainWindow", "With weld fillet"),
        QStringLiteral("with_fillet"));
    weldModel_->addItem(
        QCoreApplication::translate("MainWindow", "Without weld fillet"),
        QStringLiteral("without_fillet"));
    runButton_ = new QPushButton(
        QCoreApplication::translate("MainWindow", "Run Refined FEA + Fatigue"),
        this);
    runButton_->setProperty("primary", true);
    viewMeshButton_ = new QPushButton(
        QCoreApplication::translate("MainWindow", "View 3D mesh..."), this);
    viewMeshButton_->setEnabled(false);
    connect(runButton_, &QPushButton::clicked, this, &FEAPage::runRefinedWorkflow);
    connect(viewMeshButton_, &QPushButton::clicked, this, &FEAPage::openMeshViewer);
    controls->addWidget(new QLabel(
        QCoreApplication::translate("MainWindow", "Weld model:"), this));
    controls->addWidget(weldModel_);
    controls->addWidget(runButton_);
    controls->addWidget(viewMeshButton_);
    auto* loadExampleBtn = new QPushButton(
        QCoreApplication::translate("MainWindow", "Load Example Welded Specimen"), this);
    loadExampleBtn->setToolTip(
        QCoreApplication::translate("MainWindow",
                                    "Generate and load the parametric welded-plate specimen "
                                    "geometry into the 3D viewer"));
    connect(loadExampleBtn, &QPushButton::clicked, this, &FEAPage::loadExampleWeldedSpecimen);
    controls->addWidget(loadExampleBtn);
    controls->addStretch(1);
    layout->addLayout(controls);

    runSummary_ = new QLabel(this);
    runSummary_->setObjectName(QStringLiteral("sectionTitle"));
    layout->addWidget(runSummary_);

    workflowProgress_ = new QProgressBar(this);
    workflowProgress_->setRange(0, 1);
    workflowProgress_->setValue(0);
    workflowProgress_->setFormat(QCoreApplication::translate("MainWindow", "Idle"));
    layout->addWidget(workflowProgress_);

    log_ = new QPlainTextEdit(this);
    log_->setReadOnly(true);
    log_->setMaximumBlockCount(2000);
    layout->addWidget(log_, 1);

    workflowProcess_ = new QProcess(this);
    workflowProcess_->setProcessChannelMode(QProcess::SeparateChannels);
    connect(workflowProcess_, &QProcess::readyReadStandardOutput, this, [this] {
        const QString output =
            QString::fromLocal8Bit(workflowProcess_->readAllStandardOutput());
        if (!output.isEmpty()) {
            QTextCursor cursor = log_->textCursor();
            cursor.movePosition(QTextCursor::End);
            if (!processOutputStarted_) {
                cursor.insertBlock();
                processOutputStarted_ = true;
            }
            cursor.insertText(output);
            log_->setTextCursor(cursor);
            log_->ensureCursorVisible();
        }
    });
    connect(workflowProcess_, &QProcess::readyReadStandardError, this, [this] {
        const QString output =
            QString::fromLocal8Bit(workflowProcess_->readAllStandardError());
        if (!output.isEmpty()) {
            QTextCursor cursor = log_->textCursor();
            cursor.movePosition(QTextCursor::End);
            if (!processOutputStarted_) {
                cursor.insertBlock();
                processOutputStarted_ = true;
            }
            cursor.insertText(output);
            log_->setTextCursor(cursor);
            log_->ensureCursorVisible();
        }
    });
    connect(workflowProcess_,
            qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
            [this](int exitCode, QProcess::ExitStatus exitStatus) {
                const bool succeeded =
                    exitStatus == QProcess::NormalExit && exitCode == 0;
                workflowProgress_->setRange(0, 1);
                workflowProgress_->setValue(succeeded ? 1 : 0);
                workflowProgress_->setFormat(
                    succeeded
                        ? QCoreApplication::translate("MainWindow", "Complete")
                        : QCoreApplication::translate("MainWindow", "Failed"));
                runSummary_->setText(
                    succeeded
                        ? QCoreApplication::translate(
                              "MainWindow",
                              "Refined mesh solved; fatigue AssessmentService completed.")
                        : QCoreApplication::translate(
                              "MainWindow",
                              "Workflow failed with exit code %1.")
                              .arg(exitCode));
                if (!succeeded) {
                    log_->appendPlainText(
                        QCoreApplication::translate("MainWindow", "Workflow failed."));
                }
                viewMeshButton_->setEnabled(QFileInfo::exists(lastMeshPath_));
                updateSolverStatus();
            });
    connect(workflowProcess_, &QProcess::errorOccurred, this,
            [this](QProcess::ProcessError error) {
                const QString message = workflowProcess_->errorString();
                log_->appendPlainText(
                    QCoreApplication::translate("MainWindow", "Process error: %1")
                        .arg(message));
                if (error == QProcess::FailedToStart) {
                    workflowProgress_->setRange(0, 1);
                    workflowProgress_->setValue(0);
                    workflowProgress_->setFormat(
                        QCoreApplication::translate("MainWindow", "Failed to start"));
                    runSummary_->setText(message);
                    updateSolverStatus();
                }
            });

    updateSolverStatus();
}

void FEAPage::refresh() {
    updateSolverStatus();
}

void FEAPage::updateSolverStatus() {
    FEAExecutionService svc;
    const bool solver = svc.solverAvailable();
    const bool mesher = svc.mesherAvailable();
    const bool python = !pythonExecutable().isEmpty();
    const bool cli = !assessmentCliExecutable().isEmpty();
    const bool pipeline = QFileInfo::exists(feaPipelinePath());

    solverStatus_->setText(
        solver
            ? QCoreApplication::translate("MainWindow", "Available")
            : QCoreApplication::translate("MainWindow", "Not found"));
    solverStatus_->setProperty("ok", solver);
    solverVersion_->setText(QString::fromStdString(svc.solverVersion()));
    mesherStatus_->setText(
        mesher
            ? QCoreApplication::translate("MainWindow", "Available")
            : QCoreApplication::translate("MainWindow", "Not found"));
    mesherStatus_->setProperty("ok", mesher);

    QStringList missingTools;
    if (!python) missingTools << QStringLiteral("Python");
    if (!cli) missingTools << QStringLiteral("HSA-UQ CLI");
    if (!pipeline) missingTools << QStringLiteral("FEA pipeline");
    workflowRuntime_->setText(
        missingTools.isEmpty()
            ? QCoreApplication::translate("MainWindow", "Python + CLI ready")
            : QCoreApplication::translate("MainWindow", "Missing: %1")
                  .arg(missingTools.join(QStringLiteral(", "))));
    workflowRuntime_->setProperty("ok", missingTools.isEmpty());

    const bool processIdle =
        workflowProcess_ == nullptr || workflowProcess_->state() == QProcess::NotRunning;
    runButton_->setEnabled(solver && mesher && python && cli && pipeline && processIdle);
    viewMeshButton_->setEnabled(QFileInfo::exists(lastMeshPath_));

    solverStatus_->style()->unpolish(solverStatus_);
    solverStatus_->style()->polish(solverStatus_);
    mesherStatus_->style()->unpolish(mesherStatus_);
    mesherStatus_->style()->polish(mesherStatus_);
    workflowRuntime_->style()->unpolish(workflowRuntime_);
    workflowRuntime_->style()->polish(workflowRuntime_);
}

void FEAPage::runRefinedWorkflow() {
    FEAExecutionService svc;
    if (!svc.solverAvailable()) {
        log_->appendPlainText(
            QCoreApplication::translate("MainWindow", "CalculiX solver not "
                                                      "available."));
        return;
    }
    if (workflowProcess_->state() != QProcess::NotRunning) return;

    const QString python = pythonExecutable();
    const QString cli = assessmentCliExecutable();
    if (python.isEmpty() || cli.isEmpty()) {
        log_->appendPlainText(
            QCoreApplication::translate(
                "MainWindow", "Python or HSA-UQ CLI is unavailable; configure the workflow "
                              "runtime before starting."));
        return;
    }

    const QString weld = weldModel_->currentData().toString();
    const QString runId =
        QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyyMMdd_HHmmss_zzz"));
    const QString appData = QStandardPaths::writableLocation(
        QStandardPaths::AppDataLocation);
    if (appData.isEmpty()) {
        log_->appendPlainText(
            QCoreApplication::translate("MainWindow", "Application data directory is unavailable."));
        return;
    }
    const QString outputRoot = QDir(appData).filePath(QStringLiteral("fea"));
    const QString outputDirectory =
        QDir(outputRoot).filePath(QStringLiteral("refined_%1_%2").arg(weld, runId));
    if (!QDir().mkpath(outputDirectory)) {
        log_->appendPlainText(
            QCoreApplication::translate("MainWindow", "Could not create output directory: %1")
                .arg(outputDirectory));
        return;
    }

    const QString script = feaPipelinePath();
    workflowProcess_->setWorkingDirectory(sourceRoot());
    workflowProcess_->setProgram(python);
    workflowProcess_->setArguments(
        {QStringLiteral("-u"), script, QStringLiteral("refined"), weld,
         QStringLiteral("--out"), outputDirectory, QStringLiteral("--cli"), cli});
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("PYTHONUNBUFFERED"), QStringLiteral("1"));
    workflowProcess_->setProcessEnvironment(environment);

    lastMeshPath_ = QDir(outputDirectory).filePath(QStringLiteral("model.inp"));
    workflowProgress_->setRange(0, 0);
    workflowProgress_->setFormat(
        QCoreApplication::translate("MainWindow", "Meshing / solving / assessment..."));
    runSummary_->setText(
        QCoreApplication::translate("MainWindow", "Output: %1").arg(outputDirectory));
    log_->appendPlainText(
        QCoreApplication::translate("MainWindow", "Starting refined %1 workflow...")
            .arg(weld == QStringLiteral("with_fillet")
                     ? QCoreApplication::translate("MainWindow", "fillet")
                     : QCoreApplication::translate("MainWindow", "no-fillet")));
    log_->appendPlainText(
        QCoreApplication::translate("MainWindow", "Output directory: %1")
            .arg(outputDirectory));
    processOutputStarted_ = false;
    workflowProcess_->start();
    updateSolverStatus();
}

void FEAPage::openMeshViewer() {
    QString path = QFileInfo::exists(lastMeshPath_) ? lastMeshPath_ : QString();
    if (path.isEmpty()) {
        path = QFileDialog::getOpenFileName(
            this, QCoreApplication::translate("MainWindow", "Open CalculiX mesh"),
            QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation),
            QCoreApplication::translate("MainWindow",
                                        "CalculiX input decks (*.inp);;All files (*)"));
    }
    if (path.isEmpty()) return;

    lastMeshPath_ = path;
    MeshViewerDialog dialog(path, this);
    dialog.exec();
    viewMeshButton_->setEnabled(QFileInfo::exists(lastMeshPath_));
}

void FEAPage::loadExampleWeldedSpecimen() {
    const QString geoPath = QStringLiteral(
        "D:/HCU CQ/examples/models/welded-plate-specimen/geometry/welded_plate.geo");
    if (!QFileInfo::exists(geoPath)) {
        QMessageBox::warning(
            this, QCoreApplication::translate("MainWindow", "Example not found"),
            QCoreApplication::translate("MainWindow",
                                        "The welded specimen geometry file was not found at %1.")
                .arg(geoPath));
        return;
    }

    // Determine output .inp path based on weld model selection
    const bool withFillet =
        weldModel_->itemData(weldModel_->currentIndex()).toString()
        == QStringLiteral("with_fillet");
    const QString inpPath = QStringLiteral(
        "D:/HCU CQ/examples/models/welded-plate-specimen/geometry/"
        "welded_plate_%1.inp").arg(withFillet ? QStringLiteral("with_fillet")
                                              : QStringLiteral("without_fillet"));

    // Run Gmsh to generate the mesh (.inp and .msh)
    const QString gmshExe = QStringLiteral("D:/msys/ucrt64/bin/gmsh.exe");
    if (!QFileInfo::exists(gmshExe)) {
        QMessageBox::warning(
            this, QCoreApplication::translate("MainWindow", "Gmsh not found"),
            QCoreApplication::translate("MainWindow",
                                        "Gmsh executable was not found at %1.")
                .arg(gmshExe));
        return;
    }

    if (log_ != nullptr) {
        QTextCursor cursor = log_->textCursor();
        cursor.movePosition(QTextCursor::End);
        cursor.insertBlock();
        cursor.insertText(
            QCoreApplication::translate("MainWindow", "Generating welded specimen mesh with Gmsh...\n"));
        log_->setTextCursor(cursor);
        log_->ensureCursorVisible();
    }

    QProcess gmsh;
    gmsh.setProcessChannelMode(QProcess::SeparateChannels);
    QStringList args;
    args << geoPath << "-3" << "-o" << inpPath << "-v" << "0";
    gmsh.start(gmshExe, args);
    if (!gmsh.waitForStarted()) {
        QMessageBox::warning(
            this, QCoreApplication::translate("MainWindow", "Gmsh failed"),
            QCoreApplication::translate("MainWindow", "Could not start Gmsh."));
        return;
    }
    if (!gmsh.waitForFinished(60000)) {
        gmsh.kill();
        QMessageBox::warning(
            this, QCoreApplication::translate("MainWindow", "Gmsh timeout"),
            QCoreApplication::translate("MainWindow",
                                        "Gmsh mesh generation exceeded the time limit."));
        return;
    }

    if (!QFileInfo::exists(inpPath)) {
        QMessageBox::warning(
            this, QCoreApplication::translate("MainWindow", "Mesh generation failed"),
            QCoreApplication::translate("MainWindow",
                                        "Gmsh did not produce the expected .inp file."));
        return;
    }

    if (log_ != nullptr) {
        QTextCursor cursor = log_->textCursor();
        cursor.movePosition(QTextCursor::End);
        cursor.insertText(
            QCoreApplication::translate("MainWindow",
                                        "Welded specimen mesh generated: %1\n").arg(inpPath));
        log_->setTextCursor(cursor);
        log_->ensureCursorVisible();
    }

    lastMeshPath_ = inpPath;
    viewMeshButton_->setEnabled(true);

    MeshViewerDialog dialog(inpPath, this);
    dialog.exec();
}

} // namespace hsa::gui

