#pragma once

#include "hsa/assessment.hpp"
#include "hsa/configuration.hpp"
#include "hsa/csv_io.hpp"
#include "hsa/demo.hpp"
#include "hsa/mesh_study.hpp"
#include "hsa/report.hpp"
#include "hsa/stress_history.hpp"
#include "hsa/verification.hpp"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVector>

#include <filesystem>
#include <optional>
#include <vector>

namespace hsa::gui {

// Conversion helpers keep filesystem paths and Qt strings consistent on
// Windows without losing non-ASCII characters.
inline QString toQString(const std::filesystem::path& path) {
#ifdef _WIN32
    return QString::fromStdWString(path.wstring());
#else
    return QString::fromStdString(path.string());
#endif
}

inline std::filesystem::path fromQString(const QString& text) {
#ifdef _WIN32
    return std::filesystem::path(text.toStdWString());
#else
    return std::filesystem::path(text.toStdString());
#endif
}

struct HistoryEntry {
    QString timestampUtc;
    QString assessmentId;
    QString method;
    double hotSpotRangeMpa{0.0};
    double damage{0.0};
    QString reportPath;
    QString configurationHash;
};

class ProjectModel final : public QObject {
    Q_OBJECT

public:
    explicit ProjectModel(QObject* parent = nullptr);

    // Draft configuration edited by the pages.
    [[nodiscard]] AssessmentConfiguration& draft() { return draft_; }
    [[nodiscard]] const AssessmentConfiguration& draft() const { return draft_; }
    void touchConfiguration();

    // Dataset lifecycle.
    [[nodiscard]] bool loadDataset(const QString& path, QString* errorOut = nullptr);
    [[nodiscard]] bool loadBundledDemo(QString* errorOut = nullptr);
    [[nodiscard]] bool rebuildDataset(QString* errorOut = nullptr);
    void autoMapColumns();

    [[nodiscard]] bool hasDataset() const { return hasDataset_; }
    [[nodiscard]] const CsvTable& preview() const { return preview_; }
    [[nodiscard]] const StressDataset& dataset() const { return dataset_; }
    [[nodiscard]] QString datasetPath() const { return toQString(datasetPath_); }
    [[nodiscard]] QString datasetSha256() const { return datasetSha256_; }
    [[nodiscard]] QStringList headers() const;
    [[nodiscard]] QString mappedColumn(double ratio) const;
    void setColumnMapping(double ratio, const QString& column);

    // Configuration file and bundled demo.
    [[nodiscard]] bool openProject(const QString& path, QString* errorOut = nullptr);
    [[nodiscard]] bool saveProject(const QString& path, QString* errorOut = nullptr);
    [[nodiscard]] QString configurationPath() const { return configurationPath_; }

    // Execution.
    [[nodiscard]] bool run(QString* errorOut = nullptr);
    [[nodiscard]] bool hasResult() const { return result_.has_value(); }
    [[nodiscard]] const AssessmentResult* result() const {
        return result_ ? &result_.value() : nullptr;
    }
    [[nodiscard]] const StressDataset* resultDataset() const {
        return resultDataset_ ? &resultDataset_.value() : nullptr;
    }
    [[nodiscard]] QString lastRunTimestamp() const { return lastRunTimestamp_; }
    [[nodiscard]] QString lastError() const { return lastError_; }

    // One-click classroom demonstration. It runs the real engine four times in
    // an isolated workspace and never touches the user's project or dataset.
    [[nodiscard]] bool runClassroomDemo(QString* errorOut = nullptr);
    void resetClassroomDemo();
    [[nodiscard]] const DemoResult* classroomDemo() const {
        return classroomDemo_ ? &classroomDemo_.value() : nullptr;
    }
    [[nodiscard]] QString demoWorkspaceDirectory() const;

    // Reporting.
    [[nodiscard]] bool generateReport(const QString& parentDirectory,
                                      QString* errorOut = nullptr);
    [[nodiscard]] QString lastReportHtml() const { return toQString(lastReport_.html); }
    [[nodiscard]] QString lastReportDirectory() const {
        return lastReportDirectory_ ? toQString(lastReportDirectory_.value()) : QString();
    }
    [[nodiscard]] QString defaultReportDirectory() const;
    void setDefaultReportDirectory(const QString& directory);

    // Mesh study is attached to the next report.
    void setMeshStudy(const std::optional<MeshStudyResult>& study) { meshStudy_ = study; }
    [[nodiscard]] const std::optional<MeshStudyResult>& meshStudy() const { return meshStudy_; }

    // Verification and history.
    [[nodiscard]] VerificationReport runVerification();
    [[nodiscard]] const QVector<HistoryEntry>& history() const { return history_; }
    void clearHistory();

    [[nodiscard]] QString applicationDataDirectory() const;
    [[nodiscard]] QString bundledPlotlyPath();

signals:
    void projectReset();
    void datasetChanged();
    void configurationChanged();
    void runCompleted();
    void classroomDemoCompleted();
    void classroomDemoReset();
    void reportGenerated(const QString& htmlPath);
    void historyChanged();
    void errorOccurred(const QString& title, const QString& message);
    void statusMessage(const QString& message);

private:
    [[nodiscard]] bool installDatasetPreview(const std::filesystem::path& path,
                                             QString* errorOut);
    [[nodiscard]] bool extractResource(const QString& resource, const QString& target,
                                       QString* errorOut);
    void resetInternal();
    void loadHistory();
    void saveHistory() const;
    void recordRunHistory();

    AssessmentConfiguration draft_;
    CsvTable preview_;
    StressDataset dataset_;
    bool hasDataset_{false};
    std::filesystem::path datasetPath_;
    QString datasetSha256_;
    QString configurationPath_;

    std::optional<AssessmentResult> result_;
    std::optional<StressDataset> resultDataset_;
    std::optional<DemoResult> classroomDemo_;
    std::optional<MeshStudyResult> meshStudy_;
    ReportPaths lastReport_{};
    std::optional<std::filesystem::path> lastReportDirectory_;
    QString lastRunTimestamp_;
    QString lastError_;

    QVector<HistoryEntry> history_;
};

} // namespace hsa::gui
