#pragma once

#include "gui/project_model.hpp"

#include <QWidget>

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QProgressBar>
#include <QSpinBox>
#include <QTableWidget>
#include <QTabWidget>
#include <QVBoxLayout>

#include "hsa/fea.hpp"
#include "hsa/fea_execution_service.hpp"

class QCheckBox;
class QProcess;

namespace hsa::gui {

class PlotWidget;

enum class PageIndex {
    Overview = 0,
    NewAssessment = 1,
    ImportDataset = 2,
    Configuration = 3,
    RunAssessment = 4,
    Results = 5,
    Sensitivity = 6,
    MeshStudy = 7,
    Benchmark = 8,
    History = 9,
    Settings = 10,
    FEA = 11,
    DemoResults = 12,
};

class PageWidget : public QWidget {
    Q_OBJECT

public:
    explicit PageWidget(ProjectModel* model, QWidget* parent = nullptr);
    virtual void refresh() {}

signals:
    void navigateRequested(int pageIndex);

protected:
    [[nodiscard]] ProjectModel* model() const { return model_; }
    ProjectModel* model_{nullptr};
};

class OverviewPage final : public PageWidget {
    Q_OBJECT

public:
    explicit OverviewPage(ProjectModel* model, QWidget* parent = nullptr);
    void refresh() override;

private:
    QLabel* evidence_{nullptr};
    QLabel* verification_{nullptr};
    QLabel* datasetStatus_{nullptr};
};

class NewAssessmentPage final : public PageWidget {
    Q_OBJECT

public:
    explicit NewAssessmentPage(ProjectModel* model, QWidget* parent = nullptr);
    void refresh() override;

private:
    void syncFromDraft();
    void saveConfiguration();

    QLineEdit* projectName_{nullptr};
    QLineEdit* assessmentId_{nullptr};
    QComboBox* origin_{nullptr};
    QLineEdit* solver_{nullptr};
    QLineEdit* solverVersion_{nullptr};
    QLineEdit* stressRecovery_{nullptr};
    QLineEdit* gitSha_{nullptr};
    QPlainTextEdit* sourceDescription_{nullptr};
    QLineEdit* createdUtc_{nullptr};
    QDoubleSpinBox* thickness_{nullptr};
    QDoubleSpinBox* youngsModulus_{nullptr};
    QDoubleSpinBox* poisson_{nullptr};
    QLineEdit* materialDescription_{nullptr};
    bool updating_{false};
};

class ImportDatasetPage final : public PageWidget {
    Q_OBJECT

public:
    explicit ImportDatasetPage(ProjectModel* model, QWidget* parent = nullptr);
    void refresh() override;

private:
    void browse();
    void loadFile();
    void applyMapping();
    void populateMappingCombos();
    void refreshPreview();
    void refreshSummary();

    QLineEdit* path_{nullptr};
    QPushButton* loadButton_{nullptr};
    QLabel* summary_{nullptr};
    QLabel* sha_{nullptr};
    QTableWidget* previewTable_{nullptr};
    QComboBox* timeColumn_{nullptr};
    QComboBox* representation_{nullptr};
    QComboBox* mapping_[4]{nullptr, nullptr, nullptr, nullptr};
    QLabel* mappingStatus_{nullptr};
    bool updating_{false};
};

class ConfigurationPage final : public PageWidget {
    Q_OBJECT

public:
    explicit ConfigurationPage(ProjectModel* model, QWidget* parent = nullptr);
    void refresh() override;

private:
    void methodChanged();
    void resetIntervals();
    void updateIntervalTable();
    void readIntervalTable();
    void updateValidation();
    void saveConfiguration();
    void applyMethodRatios();

    QComboBox* method_{nullptr};
    QLabel* ratios_{nullptr};
    QComboBox* rainflow_{nullptr};
    QDoubleSpinBox* fatigueClass_{nullptr};
    QDoubleSpinBox* m1_{nullptr};
    QDoubleSpinBox* m2_{nullptr};
    QDoubleSpinBox* nC_{nullptr};
    QDoubleSpinBox* nKnee_{nullptr};
    QDoubleSpinBox* nCut_{nullptr};
    QComboBox* convention_{nullptr};
    QDoubleSpinBox* tRef_{nullptr};
    QDoubleSpinBox* nt_{nullptr};
    QCheckBox* robustnessEnabled_{nullptr};
    QSpinBox* samplesPerAxis_{nullptr};
    QTableWidget* intervals_{nullptr};
    QLabel* validation_{nullptr};
    bool updating_{false};
};

class RunAssessmentPage final : public PageWidget {
    Q_OBJECT

public:
    explicit RunAssessmentPage(ProjectModel* model, QWidget* parent = nullptr);
    void refresh() override;

private:
    void runAssessment();
    void generateReport();
    void appendLog(const QString& message);
    void browseReportDirectory();

    QLabel* readiness_{nullptr};
    QPushButton* runButton_{nullptr};
    QLabel* status_{nullptr};
    QPlainTextEdit* log_{nullptr};
    QLabel* resultSummary_{nullptr};
    QLineEdit* reportDirectory_{nullptr};
    QPushButton* generateButton_{nullptr};
    QPushButton* openReportButton_{nullptr};
    QLabel* reportStatus_{nullptr};
    QProgressBar* runProgress_{nullptr};
    QWidget* toastHost_{nullptr};
};

class ResultsPage final : public PageWidget {
    Q_OBJECT

public:
    explicit ResultsPage(ProjectModel* model, QWidget* parent = nullptr);
    void refresh() override;

private:
    void rebuild();
    void buildEmptyState(QVBoxLayout* layout);
    void buildSummaryTab(QTabWidget* tabs);
    void buildHistoryTab(QTabWidget* tabs);
    void buildRainflowTab(QTabWidget* tabs);
    void buildSnTab(QTabWidget* tabs);
    void generateReport();
    void exportResults();
    void openReport();
    void openReportFolder();

    QLabel* title_{nullptr};
    QLabel* badge_{nullptr};
    QVBoxLayout* body_{nullptr};
    QWidget* bodyWidget_{nullptr};
};

class SensitivityPage final : public PageWidget {
    Q_OBJECT

public:
    explicit SensitivityPage(ProjectModel* model, QWidget* parent = nullptr);
    void refresh() override;

private:
    QVBoxLayout* body_{nullptr};
    QWidget* bodyWidget_{nullptr};
};

class MeshStudyPage final : public PageWidget {
    Q_OBJECT

public:
    explicit MeshStudyPage(ProjectModel* model, QWidget* parent = nullptr);
    void refresh() override;

private:
    void loadIllustrativePreset();
    void analyze();
    void updateResults();

    QTableWidget* levels_{nullptr};
    QTableWidget* comparisons_{nullptr};
    QLabel* gciSummary_{nullptr};
    QLabel* notes_{nullptr};
    PlotWidget* plot_{nullptr};
    QLabel* provenance_{nullptr};
    bool analyzed_{false};
    MeshStudyResult study_{};
};

class BenchmarkPage final : public PageWidget {
    Q_OBJECT

public:
    explicit BenchmarkPage(ProjectModel* model, QWidget* parent = nullptr);
    void refresh() override;

private:
    QTableWidget* table_{nullptr};
    QLabel* summary_{nullptr};

public slots:
    void runVerification();
};

class HistoryPage final : public PageWidget {
    Q_OBJECT

public:
    explicit HistoryPage(ProjectModel* model, QWidget* parent = nullptr);
    void refresh() override;

private:
    void openSelectedReport();
    void openSelectedFolder();

    QTableWidget* table_{nullptr};
    QLabel* summary_{nullptr};
};

class SettingsPage final : public PageWidget {
    Q_OBJECT

public:
    explicit SettingsPage(ProjectModel* model, QWidget* parent = nullptr);
    void refresh() override;

signals:
    void reducedMotionChanged(bool enabled);

private:
    void browseReportDirectory();
    void saveReportDirectory();

    QLineEdit* reportDirectory_{nullptr};
    QLabel* dataDirectory_{nullptr};
    QLabel* plotlyStatus_{nullptr};
    QComboBox* themeSelector_{nullptr};
    QComboBox* languageSelector_{nullptr};
    QCheckBox* reducedMotionToggle_{nullptr};
};

class DemoResultsPage final : public PageWidget {
    Q_OBJECT

public:
    explicit DemoResultsPage(ProjectModel* model, QWidget* parent = nullptr);
    void refresh() override;

private:
    void runDemo();
    void rebuild();
    void buildEmptyState(QVBoxLayout* layout);
    void buildOverviewTab(QTabWidget* tabs);
    void buildHistoryTab(QTabWidget* tabs);
    void buildExtrapolationTab(QTabWidget* tabs);
    void buildRainflowTab(QTabWidget* tabs);
    void buildSnTab(QTabWidget* tabs);
    void buildDamageTab(QTabWidget* tabs);
    void buildThicknessTab(QTabWidget* tabs);
    void buildRobustnessTab(QTabWidget* tabs);
    void buildAuditTab(QTabWidget* tabs);

    QLabel* status_{nullptr};
    QPushButton* runButton_{nullptr};
    QPushButton* reportButton_{nullptr};
    QPushButton* folderButton_{nullptr};
    QPushButton* resetButton_{nullptr};
    QVBoxLayout* body_{nullptr};
    QWidget* bodyWidget_{nullptr};
};

class FEAPage final : public PageWidget {
    Q_OBJECT

public:
    explicit FEAPage(ProjectModel* model, QWidget* parent = nullptr);
    void refresh() override;

private:
    void updateSolverStatus();
    void runRefinedWorkflow();
    void openMeshViewer();
    void loadExampleWeldedSpecimen();

    QLabel* solverStatus_{nullptr};
    QLabel* solverVersion_{nullptr};
    QLabel* mesherStatus_{nullptr};
    QLabel* workflowRuntime_{nullptr};
    QLabel* runSummary_{nullptr};
    QPlainTextEdit* log_{nullptr};
    QPushButton* runButton_{nullptr};
    QPushButton* viewMeshButton_{nullptr};
    QComboBox* weldModel_{nullptr};
    QProgressBar* workflowProgress_{nullptr};
    QProcess* workflowProcess_{nullptr};
    bool processOutputStarted_{false};
    QString lastMeshPath_;
};

} // namespace hsa::gui
