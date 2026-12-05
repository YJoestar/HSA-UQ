#include "gui/project_model.hpp"

#include "hsa/configuration_json.hpp"
#include "hsa/serialization.hpp"
#include "hsa/sha256.hpp"
#include "hsa/version.hpp"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

namespace hsa::gui {
namespace {

std::string utf8Path(const std::filesystem::path& path) {
    const auto text = path.u8string();
    return std::string(reinterpret_cast<const char*>(text.data()), text.size());
}

AssessmentConfiguration makeDefaultConfiguration() {
    AssessmentConfiguration config;
    config.schema_version = kSchemaVersion;
    config.project_name = "Untitled welded-plate assessment";
    config.assessment_id = "untitled-assessment";
    config.provenance.data_origin = "synthetic";
    config.provenance.solver = "User-defined";
    config.provenance.solver_version = "1.0";
    config.provenance.stress_recovery = "Specified by analyst";
    config.provenance.git_sha = "not-recorded";
    config.provenance.source_description =
        "Describe the origin and recovery method of the stress history.";
    config.provenance.created_utc =
        QDateTime::currentDateTimeUtc().toString(Qt::ISODate).toStdString();

    config.geometry.plate_thickness_mm = 30.0;
    config.geometry.hot_spot_type = "a";
    config.geometry.joint_family = "welded_plate";
    config.material.youngs_modulus_gpa = 210.0;
    config.material.poisson_ratio = 0.3;
    config.material.description = "Structural steel (user must confirm)";

    config.stress_history.time_column.clear();
    config.stress_history.time_unit = "s";
    config.stress_history.stress_unit = "MPa";
    config.stress_history.representation = HotSpotRepresentation::Sampled;

    config.extrapolation.method = "comparison";
    config.extrapolation.reference_distances_ratio = {0.4, 0.9, 1.0, 1.4};
    config.extrapolation.rainflow_convention = "thesis_four_point";

    config.sn.fatigue_class_mpa = 90.0;
    config.sn.m1 = 3.0;
    config.sn.m2 = 5.0;
    config.sn.n_c = 2.0e6;
    config.sn.n_knee = 1.0e7;
    config.sn.n_cut = 1.0e8;
    config.sn.convention = FatigueConvention::VariableAmplitude;

    config.thickness_correction.t_ref_mm = 25.0;
    config.thickness_correction.n_t = 0.2;

    config.robustness.enabled = false;
    config.robustness.samples_per_axis = 3;
    config.robustness.notes =
        "Deterministic reference-distance sensitivity; not probabilistic uncertainty "
        "propagation.";
    config.robustness.intervals = {
        DistanceInterval{0.4, 0.35, 0.45, true}, DistanceInterval{0.9, 0.85, 0.95, true},
        DistanceInterval{1.0, 0.90, 1.10, true}, DistanceInterval{1.4, 1.35, 1.45, true}};
    return config;
}

AssessmentConfiguration makeDemoConfiguration() {
    AssessmentConfiguration config = makeDefaultConfiguration();
    config.project_name = "Synthetic Demonstration - Welded Plate Hot Spot";
    config.assessment_id = "demo-comparison";
    config.provenance.data_origin = "synthetic";
    config.provenance.solver = "HSA-UQ synthetic field generator";
    config.provenance.solver_version = "1.0";
    config.provenance.stress_recovery =
        "Analytical quadratic surface field sampled at x/t = 0.4, 0.9, 1.0, 1.4";
    config.provenance.git_sha = "demo-dataset";
    config.provenance.source_description =
        "Deterministic multi-harmonic demonstration history. Not finite-element data and not "
        "experimental evidence.";
    config.provenance.created_utc = "2026-12-04T00:00:00Z";
    config.geometry.plate_thickness_mm = 30.0;
    config.material.description = "Structural steel, demonstration values";
    config.extrapolation.method = "comparison";
    config.extrapolation.reference_distances_ratio = {0.4, 0.9, 1.0, 1.4};
    config.robustness.enabled = true;
    config.robustness.samples_per_axis = 3;
    config.robustness.intervals = {
        DistanceInterval{0.4, 0.40, 0.50, true}, DistanceInterval{0.9, 0.85, 0.95, true},
        DistanceInterval{1.0, 0.90, 1.10, true}, DistanceInterval{1.4, 1.35, 1.40, true}};
    config.robustness.notes =
        "Demonstration intervals kept inside the sampled reference-distance range. These are "
        "deterministic sensitivity bounds, not probabilistic uncertainty.";
    return config;
}

QString sanitizedDirectoryName(const QString& text) {
    QString result = text;
    static const QRegularExpression invalid(QStringLiteral("[^A-Za-z0-9._-]+"));
    result.replace(invalid, "-");
    result = result.trimmed();
    while (result.endsWith('-') || result.endsWith('.')) result.chop(1);
    if (result.isEmpty()) result = "assessment";
    return result;
}

QString ratioToken(double ratio, const QString& separator) {
    QString text = QString::number(ratio, 'f', 1);
    text.replace('.', separator);
    return text;
}

bool headerHasRatio(const QString& header, double ratio) {
    const QString lower = header.toLower();
    for (const QString& separator : {QStringLiteral("."), QStringLiteral("p"),
                                     QStringLiteral("_"), QStringLiteral("-")}) {
        if (lower.contains(ratioToken(ratio, separator))) return true;
    }
    return false;
}

} // namespace

ProjectModel::ProjectModel(QObject* parent) : QObject(parent) {
    draft_ = makeDefaultConfiguration();
    loadHistory();
}

void ProjectModel::resetInternal() {
    draft_ = makeDefaultConfiguration();
    preview_ = CsvTable{};
    dataset_ = StressDataset{};
    hasDataset_ = false;
    datasetPath_.clear();
    datasetSha256_.clear();
    configurationPath_.clear();
    result_.reset();
    resultDataset_.reset();
    meshStudy_.reset();
    lastReport_ = ReportPaths{};
    lastReportDirectory_.reset();
    lastRunTimestamp_.clear();
    lastError_.clear();
    emit projectReset();
}

void ProjectModel::touchConfiguration() {
    result_.reset();
    resultDataset_.reset();
    emit configurationChanged();
}

QStringList ProjectModel::headers() const {
    QStringList values;
    for (const auto& header : preview_.headers) values << QString::fromStdString(header);
    return values;
}

QString ProjectModel::mappedColumn(double ratio) const {
    const std::string* column = draft_.stress_history.columnForRatio(ratio);
    return column == nullptr ? QString() : QString::fromStdString(*column);
}

void ProjectModel::setColumnMapping(double ratio, const QString& column) {
    auto& columns = draft_.stress_history.columns;
    columns.erase(std::remove_if(columns.begin(), columns.end(),
                                 [ratio](const StressColumnMapping& mapping) {
                                     return std::abs(mapping.ratio_to_thickness - ratio) <= 1e-12;
                                 }),
                  columns.end());
    if (!column.isEmpty()) {
        columns.push_back(StressColumnMapping{ratio, column.toStdString()});
    }
    std::sort(columns.begin(), columns.end(),
              [](const StressColumnMapping& a, const StressColumnMapping& b) {
                  return a.ratio_to_thickness < b.ratio_to_thickness;
              });
    touchConfiguration();
}

void ProjectModel::autoMapColumns() {
    if (preview_.headers.empty()) return;
    const QStringList available = headers();

    QString timeColumn = QString::fromStdString(draft_.stress_history.time_column);
    if (!available.contains(timeColumn)) {
        timeColumn.clear();
        for (const auto& header : available) {
            if (header.contains(QStringLiteral("time"), Qt::CaseInsensitive)) {
                timeColumn = header;
                break;
            }
        }
        if (timeColumn.isEmpty()) timeColumn = available.front();
    }
    draft_.stress_history.time_column = timeColumn.toStdString();

    draft_.stress_history.columns.clear();
    const std::vector<double> ratios{0.4, 0.9, 1.0, 1.4};
    QStringList remaining;
    for (const auto& header : available) {
        if (header != timeColumn) remaining << header;
    }

    QStringList detected(ratios.size());
    QStringList unmatched;
    for (const auto& header : remaining) {
        bool matched = false;
        for (std::size_t i = 0; i < ratios.size(); ++i) {
            if (detected[static_cast<int>(i)].isEmpty() &&
                headerHasRatio(header, ratios[i])) {
                detected[static_cast<int>(i)] = header;
                matched = true;
                break;
            }
        }
        if (!matched) unmatched << header;
    }

    std::vector<double> fallbackRatios;
    if (remaining.size() == 2) {
        fallbackRatios = {0.4, 1.0};
    } else if (remaining.size() == 3) {
        fallbackRatios = {0.4, 0.9, 1.4};
    } else if (remaining.size() >= 4) {
        fallbackRatios = {0.4, 0.9, 1.0, 1.4};
    } else if (remaining.size() == 1) {
        fallbackRatios = {0.4};
    }

    int fallbackIndex = 0;
    for (std::size_t i = 0; i < ratios.size(); ++i) {
        if (!detected[static_cast<int>(i)].isEmpty()) {
            draft_.stress_history.columns.push_back(
                StressColumnMapping{ratios[i], detected[static_cast<int>(i)].toStdString()});
            continue;
        }
        if (fallbackIndex < static_cast<int>(fallbackRatios.size()) &&
            std::abs(fallbackRatios[static_cast<std::size_t>(fallbackIndex)] - ratios[i]) <=
                1e-12) {
            const auto iterator = std::find_if(
                remaining.begin(), remaining.end(), [&](const QString& header) {
                    return !detected.contains(header);
                });
            if (iterator != remaining.end()) {
                draft_.stress_history.columns.push_back(
                    StressColumnMapping{ratios[i], iterator->toStdString()});
                unmatched.removeAll(*iterator);
            }
            ++fallbackIndex;
        }
    }

    for (const auto& header : unmatched) {
        (void)header;
    }
    std::sort(draft_.stress_history.columns.begin(), draft_.stress_history.columns.end(),
              [](const StressColumnMapping& a, const StressColumnMapping& b) {
                  return a.ratio_to_thickness < b.ratio_to_thickness;
              });
}

bool ProjectModel::rebuildDataset(QString* errorOut) {
    auto failWith = [&](const QString& message) {
        lastError_ = message;
        if (errorOut != nullptr) *errorOut = message;
        return false;
    };
    if (preview_.headers.empty()) {
        return failWith(QStringLiteral("No dataset has been imported."));
    }
    if (draft_.stress_history.columns.empty()) {
        return failWith(QStringLiteral("No stress columns are mapped."));
    }
    draft_.stress_history.file = utf8Path(datasetPath_);
    const std::string label = draft_.provenance.data_origin + " dataset: " +
                              datasetPath_.filename().string();
    auto built = buildStressDataset(preview_, draft_.stress_history, label);
    if (!built) {
        hasDataset_ = false;
        return failWith(QString::fromStdString(built.error().toString()));
    }
    dataset_ = std::move(built.value());
    hasDataset_ = true;
    auto hash = sha256FileHex(datasetPath_);
    if (hash) datasetSha256_ = QString::fromStdString(hash.value());
    result_.reset();
    resultDataset_.reset();
    emit datasetChanged();
    emit statusMessage(QStringLiteral("Dataset validated: %1 samples, %2 mapped columns.")
                           .arg(dataset_.sampleCount())
                           .arg(dataset_.columnCount()));
    return true;
}

bool ProjectModel::installDatasetPreview(const std::filesystem::path& path,
                                         QString* errorOut) {
    auto table = loadCsvFile(path);
    if (!table) {
        const QString message = QString::fromStdString(table.error().toString());
        lastError_ = message;
        if (errorOut != nullptr) *errorOut = message;
        return false;
    }
    preview_ = std::move(table.value());
    datasetPath_ = std::filesystem::absolute(path);
    datasetSha256_.clear();
    hasDataset_ = false;
    result_.reset();
    resultDataset_.reset();
    meshStudy_.reset();
    lastReport_ = ReportPaths{};
    lastReportDirectory_.reset();
    draft_.stress_history.file = utf8Path(datasetPath_);
    autoMapColumns();
    auto hash = sha256FileHex(datasetPath_);
    if (hash) datasetSha256_ = QString::fromStdString(hash.value());
    emit datasetChanged();
    if (!rebuildDataset(errorOut)) return false;
    return true;
}

bool ProjectModel::loadDataset(const QString& path, QString* errorOut) {
    if (path.trimmed().isEmpty()) {
        const QString message = QStringLiteral("Choose a dataset file first.");
        lastError_ = message;
        if (errorOut != nullptr) *errorOut = message;
        return false;
    }
    const bool ok = installDatasetPreview(fromQString(path), errorOut);
    if (!ok) emit errorOccurred(QStringLiteral("Dataset could not be loaded"), lastError_);
    return ok;
}

bool ProjectModel::loadBundledDemo(QString* errorOut) {
    const QString target =
        QDir(applicationDataDirectory()).filePath(QStringLiteral("demo/demo_stress_history.csv"));
    QString extractError;
    if (!extractResource(QStringLiteral(":/resources/demo/demo_stress_history.csv"), target,
                         &extractError)) {
        // Fallback for a developer checkout where the resource may not be present yet.
        const QString fallback =
            QDir(QDir::currentPath()).filePath(QStringLiteral("datasets/synthetic/"
                                                              "demo_stress_history.csv"));
        if (!QFileInfo::exists(fallback)) {
            lastError_ = extractError;
            if (errorOut != nullptr) *errorOut = extractError;
            emit errorOccurred(QStringLiteral("Bundled demonstration unavailable"), lastError_);
            return false;
        }
        QDir().mkpath(QFileInfo(target).absolutePath());
        QFile::remove(target);
        if (!QFile::copy(fallback, target)) {
            lastError_ = QStringLiteral("Could not copy the demonstration dataset.");
            if (errorOut != nullptr) *errorOut = lastError_;
            return false;
        }
    }

    resetInternal();
    draft_ = makeDemoConfiguration();
    emit configurationChanged();
    const bool ok = installDatasetPreview(fromQString(target), errorOut);
    if (!ok) {
        emit errorOccurred(QStringLiteral("Demonstration could not be loaded"), lastError_);
        return false;
    }
    emit statusMessage(
        QStringLiteral("Bundled synthetic demonstration loaded. It is not FEA or experimental "
                       "evidence."));
    return true;
}

bool ProjectModel::openProject(const QString& path, QString* errorOut) {
    auto loaded = loadConfigurationFile(fromQString(path));
    if (!loaded) {
        const QString message = QString::fromStdString(loaded.error().toString());
        lastError_ = message;
        if (errorOut != nullptr) *errorOut = message;
        return false;
    }
    auto table = loadCsvFile(loaded.value().datasetPath);
    if (!table) {
        const QString message = QString::fromStdString(table.error().toString());
        lastError_ = message;
        if (errorOut != nullptr) *errorOut = message;
        return false;
    }
    preview_ = std::move(table.value());
    datasetPath_ = loaded.value().datasetPath;
    configurationPath_ = toQString(loaded.value().configurationPath);
    draft_ = std::move(loaded.value().config);
    draft_.stress_history.file = utf8Path(datasetPath_);
    datasetSha256_.clear();
    result_.reset();
    resultDataset_.reset();
    meshStudy_.reset();
    lastReport_ = ReportPaths{};
    lastReportDirectory_.reset();
    auto hash = sha256FileHex(datasetPath_);
    if (hash) datasetSha256_ = QString::fromStdString(hash.value());
    emit datasetChanged();
    emit configurationChanged();
    const bool rebuilt = rebuildDataset(errorOut);
    if (!rebuilt) {
        emit errorOccurred(QStringLiteral("Project dataset could not be rebuilt"), lastError_);
        return false;
    }
    emit statusMessage(QStringLiteral("Project opened: %1")
                           .arg(QFileInfo(path).fileName()));
    return true;
}

bool ProjectModel::saveProject(const QString& path, QString* errorOut) {
    auto document = configurationToJson(draft_);
    if (!datasetPath_.empty()) {
        std::error_code ec;
        const auto configPath = fromQString(path);
        const auto parent = configPath.has_parent_path() ? configPath.parent_path()
                                                         : std::filesystem::current_path();
        const auto relative = std::filesystem::relative(datasetPath_, parent, ec);
        document["stress_history"]["file"] =
            ec ? utf8Path(datasetPath_) : utf8Path(relative);
    }
    auto written = writeJsonFile(fromQString(path), document);
    if (!written) {
        const QString message = QString::fromStdString(written.error().toString());
        lastError_ = message;
        if (errorOut != nullptr) *errorOut = message;
        return false;
    }
    configurationPath_ = path;
    emit statusMessage(QStringLiteral("Configuration saved: %1").arg(path));
    return true;
}

bool ProjectModel::run(QString* errorOut) {
    auto failWith = [&](const QString& message) {
        lastError_ = message;
        if (errorOut != nullptr) *errorOut = message;
        emit errorOccurred(QStringLiteral("Assessment could not run"), message);
        return false;
    };
    if (preview_.headers.empty()) {
        return failWith(QStringLiteral("Import a dataset before running the assessment."));
    }
    if (!hasDataset_) {
        QString rebuildError;
        if (!rebuildDataset(&rebuildError)) return failWith(rebuildError);
    }
    draft_.stress_history.file = utf8Path(datasetPath_);

    std::vector<std::string> columns;
    columns.reserve(dataset_.columns().size());
    for (const auto& column : dataset_.columns()) columns.push_back(column.name);

    auto valid = validateConfiguration(draft_, columns);
    if (!valid) return failWith(QString::fromStdString(valid.error().toString()));

    auto curveParameters = SNParameters::create(
        draft_.sn.fatigue_class_mpa, draft_.sn.m1, draft_.sn.m2, draft_.sn.n_knee,
        draft_.sn.n_cut, draft_.sn.convention, draft_.sn.n_c);
    if (!curveParameters) {
        return failWith(QString::fromStdString(curveParameters.error().toString()));
    }
    ThicknessCorrection thickness(draft_.thickness_correction.t_ref_mm,
                                  draft_.thickness_correction.n_t);
    auto thicknessValid = thickness.validate(draft_.geometry.plate_thickness_mm);
    if (!thicknessValid) {
        return failWith(QString::fromStdString(thicknessValid.error().toString()));
    }

    const std::string configJson = configurationToJson(draft_).dump(2) + "\n";
    const std::string configHash = sha256Hex(configJson);
    const std::string configurationPath =
        configurationPath_.isEmpty() ? std::string("(in-memory GUI configuration)")
                                     : configurationPath_.toStdString();

    AssessmentService service;
    auto executed = service.run(draft_, dataset_, datasetPath_.string(), configurationPath,
                                configHash, datasetSha256_.toStdString());
    if (!executed) return failWith(QString::fromStdString(executed.error().toString()));

    result_ = std::move(executed.value());
    resultDataset_ = dataset_;
    lastRunTimestamp_ = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    lastError_.clear();
    recordRunHistory();
    emit runCompleted();
    emit statusMessage(QStringLiteral("Assessment completed: %1 method(s).")
                           .arg(result_->methods.size()));
    return true;
}

bool ProjectModel::runClassroomDemo(QString* errorOut) {
    auto failWith = [&](const QString& message) {
        lastError_ = message;
        if (errorOut != nullptr) *errorOut = message;
        emit errorOccurred(QStringLiteral("Classroom demonstration could not run"), message);
        return false;
    };
    const QString plotly = bundledPlotlyPath();
    if (plotly.isEmpty()) {
        return failWith(QStringLiteral("The vendored Plotly.js resource could not be extracted."));
    }

    DemoOptions options;
    options.workspaceRoot = fromQString(demoWorkspaceDirectory());
    options.plotlyScriptPath = fromQString(plotly);
    options.writeReport = true;
    options.runDeterminismCheck = true;
    options.progress = [this](const DemoProgress& progress) {
        const QString message =
            progress.total > 0
                ? QStringLiteral("Classroom demo %1/%2 - %3")
                      .arg(progress.completed)
                      .arg(progress.total)
                      .arg(QString::fromStdString(progress.message))
                : QString::fromStdString(progress.message);
        emit statusMessage(message);
    };

    auto result = ClassroomDemoRunner::run(options);
    if (!result) {
        return failWith(QString::fromStdString(result.error().toString()));
    }
    classroomDemo_ = std::move(result.value());
    lastError_.clear();
    emit classroomDemoCompleted();
    emit statusMessage(
        QStringLiteral("Classroom demonstration complete: %1 validation checks passed, "
                       "%2 failed. Report: %3")
            .arg(classroomDemo_->validation.passed)
            .arg(classroomDemo_->validation.failed)
            .arg(toQString(classroomDemo_->reportPath)));
    return true;
}

void ProjectModel::resetClassroomDemo() {
    std::error_code ec;
    const auto workspace = fromQString(demoWorkspaceDirectory());
    std::filesystem::remove_all(workspace, ec);
    classroomDemo_.reset();
    if (ec) {
        emit errorOccurred(QStringLiteral("Classroom demonstration reset"),
                           QString::fromStdString(ec.message()));
    }
    emit classroomDemoReset();
    emit statusMessage(QStringLiteral("Classroom demonstration workspace reset."));
}

QString ProjectModel::demoWorkspaceDirectory() const {
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (base.isEmpty()) base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (base.isEmpty()) base = applicationDataDirectory();
    return QDir(base).filePath(QStringLiteral("ClassroomDemo"));
}

bool ProjectModel::generateReport(const QString& parentDirectory, QString* errorOut) {
    auto failWith = [&](const QString& message) {
        lastError_ = message;
        if (errorOut != nullptr) *errorOut = message;
        emit errorOccurred(QStringLiteral("Report could not be generated"), message);
        return false;
    };
    if (!result_ || !resultDataset_) {
        return failWith(QStringLiteral("Run an assessment before generating a report."));
    }
    if (parentDirectory.trimmed().isEmpty()) {
        return failWith(QStringLiteral("Choose a report output directory."));
    }
    const QString plotly = bundledPlotlyPath();
    if (plotly.isEmpty()) {
        return failWith(QStringLiteral("The vendored Plotly.js resource could not be extracted."));
    }

    const auto output = fromQString(parentDirectory) /
                        sanitizedDirectoryName(QString::fromStdString(result_->assessment_id))
                            .toStdString();
    ReportOptions options;
    options.outputDirectory = output;
    options.plotlyScriptPath = fromQString(plotly);
    options.meshStudy = meshStudy_;
    options.verification = runVerification();
    options.reportTitle =
        "HSA-UQ Assessment Report - " + result_->configuration.project_name;
    auto generated = ReportGenerator::generate(*result_, *resultDataset_, options);
    if (!generated) return failWith(QString::fromStdString(generated.error().toString()));

    lastReport_ = generated.value();
    lastReportDirectory_ = output;
    if (!history_.isEmpty()) {
        history_.first().reportPath = toQString(lastReport_.html);
        saveHistory();
        emit historyChanged();
    }
    setDefaultReportDirectory(parentDirectory);
    emit reportGenerated(toQString(lastReport_.html));
    emit statusMessage(QStringLiteral("Offline report written: %1")
                           .arg(toQString(lastReport_.html)));
    return true;
}

QString ProjectModel::defaultReportDirectory() const {
    QSettings settings;
    const QString stored = settings.value(QStringLiteral("reports/defaultDirectory")).toString();
    if (!stored.isEmpty()) return stored;
    QString documents = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (documents.isEmpty()) documents = QDir::homePath();
    return QDir(documents).filePath(QStringLiteral("HSA-UQ Reports"));
}

void ProjectModel::setDefaultReportDirectory(const QString& directory) {
    QSettings settings;
    settings.setValue(QStringLiteral("reports/defaultDirectory"), directory);
}

VerificationReport ProjectModel::runVerification() {
    return BenchmarkRunner::runCoreVerification();
}

QString ProjectModel::applicationDataDirectory() const {
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (base.isEmpty()) base = QDir(QDir::homePath()).filePath(QStringLiteral(".hsa-uq"));
    QDir().mkpath(base);
    return base;
}

QString ProjectModel::bundledPlotlyPath() {
    const QString directory = QDir(applicationDataDirectory()).filePath(QStringLiteral("plotly"));
    const QString target = QDir(directory).filePath(QStringLiteral("plotly.min.js"));
    QFileInfo info(target);
    if (info.exists() && info.size() > 100000) return target;

    QString error;
    if (!extractResource(QStringLiteral(":/resources/web/plotly.min.js"), target, &error)) {
        return QString();
    }
    if (!extractResource(QStringLiteral(":/resources/web/PLOTLY_LICENSE.txt"),
                         QDir(directory).filePath(QStringLiteral("PLOTLY_LICENSE.txt")), &error)) {
        // Non-fatal: the report remains valid without the bundled license copy.
    }
    return target;
}

bool ProjectModel::extractResource(const QString& resource, const QString& target,
                                   QString* errorOut) {
    QFile source(resource);
    if (!source.open(QIODevice::ReadOnly)) {
        if (errorOut != nullptr) *errorOut = QStringLiteral("Missing resource: %1").arg(resource);
        return false;
    }
    QDir().mkpath(QFileInfo(target).absolutePath());
    QFile destination(target);
    if (!destination.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (errorOut != nullptr) {
            *errorOut = QStringLiteral("Could not write: %1").arg(target);
        }
        return false;
    }
    const QByteArray payload = source.readAll();
    if (destination.write(payload) != payload.size()) {
        if (errorOut != nullptr) {
            *errorOut = QStringLiteral("Incomplete write: %1").arg(target);
        }
        return false;
    }
    return true;
}

void ProjectModel::recordRunHistory() {
    if (!result_) return;
    const auto* primary = result_->primary();
    if (primary == nullptr) return;
    HistoryEntry entry;
    entry.timestampUtc = lastRunTimestamp_;
    entry.assessmentId = QString::fromStdString(result_->assessment_id);
    entry.method = QString::fromStdString(primary->method);
    entry.hotSpotRangeMpa = primary->pipeline.hot_spot_range_corrected_mpa;
    entry.damage = primary->pipeline.damage.total_damage;
    entry.configurationHash = QString::fromStdString(result_->configuration_sha256);
    history_.prepend(entry);
    while (history_.size() > 100) history_.removeLast();
    saveHistory();
    emit historyChanged();
}

void ProjectModel::clearHistory() {
    history_.clear();
    saveHistory();
    emit historyChanged();
}

void ProjectModel::loadHistory() {
    history_.clear();
    const QString path = QDir(applicationDataDirectory()).filePath(QStringLiteral("history.json"));
    std::ifstream stream(fromQString(path), std::ios::binary);
    if (!stream) return;
    try {
        nlohmann::json document;
        stream >> document;
        if (!document.contains("entries") || !document.at("entries").is_array()) return;
        for (const auto& item : document.at("entries")) {
            if (!item.is_object()) continue;
            HistoryEntry entry;
            entry.timestampUtc = QString::fromStdString(item.value("timestamp_utc", ""));
            entry.assessmentId = QString::fromStdString(item.value("assessment_id", ""));
            entry.method = QString::fromStdString(item.value("method", ""));
            entry.hotSpotRangeMpa = item.value("hot_spot_range_mpa", 0.0);
            entry.damage = item.value("damage", 0.0);
            entry.reportPath = QString::fromStdString(item.value("report_path", ""));
            entry.configurationHash = QString::fromStdString(item.value("configuration_sha256", ""));
            history_.push_back(entry);
        }
    } catch (const std::exception&) {
        history_.clear();
    }
}

void ProjectModel::saveHistory() const {
    nlohmann::ordered_json entries = nlohmann::ordered_json::array();
    for (const auto& entry : history_) {
        entries.push_back(nlohmann::ordered_json{
            {"timestamp_utc", entry.timestampUtc.toStdString()},
            {"assessment_id", entry.assessmentId.toStdString()},
            {"method", entry.method.toStdString()},
            {"hot_spot_range_mpa", entry.hotSpotRangeMpa},
            {"damage", entry.damage},
            {"report_path", entry.reportPath.toStdString()},
            {"configuration_sha256", entry.configurationHash.toStdString()}});
    }
    nlohmann::ordered_json document;
    document["schema"] = "hsa-uq-gui-history/1.0";
    document["entries"] = std::move(entries);
    const QString path = QDir(applicationDataDirectory()).filePath(QStringLiteral("history.json"));
    std::ofstream stream(fromQString(path), std::ios::binary);
    if (stream) stream << document.dump(2) << '\n';
}

} // namespace hsa::gui
