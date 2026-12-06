#include "hsa/demo.hpp"

#ifndef HSA_UQ_SOURCE_DIR
#define HSA_UQ_SOURCE_DIR "."
#endif

#include "hsa/audit.hpp"
#include "hsa/fea_execution_service.hpp"
#include "hsa/rainflow.hpp"
#include "hsa/serialization.hpp"
#include "hsa/sha256.hpp"
#include "hsa/sn_curve.hpp"
#include "hsa/version.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <string>

namespace hsa {
namespace {

using ordered_json = nlohmann::ordered_json;

constexpr double kTimeStep = 0.02;
constexpr double kBlockB = 0.15;
constexpr double kBlockC = 0.25;

struct DemoBlock {
    int cycles;
    double amplitudeMpa;
    double periodS;
};

constexpr DemoBlock kBlocks[] = {
    {8, 45.0, 2.4},
    {10, 21.0, 1.6},
    {12, 12.0, 1.2},
};

std::string pathUtf8(const std::filesystem::path& path) {
    const auto text = path.u8string();
    return std::string(reinterpret_cast<const char*>(text.data()), text.size());
}

std::string utcTimestamp() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t time = std::chrono::system_clock::to_time_t(now);
    std::tm utc{};
#if defined(_WIN32)
    gmtime_s(&utc, &time);
#else
    gmtime_r(&time, &utc);
#endif
    std::ostringstream out;
    out << std::put_time(&utc, "%Y-%m-%dT%H:%M:%SZ");
    return out.str();
}

std::string formatNumber(double value, int digits = 6) {
    std::ostringstream out;
    out << std::setprecision(digits) << value;
    return out.str();
}

bool writeTextFile(const std::filesystem::path& path, const std::string& text) {
    std::ofstream stream(path, std::ios::binary | std::ios::trunc);
    if (!stream) return false;
    stream << text;
    return static_cast<bool>(stream);
}

Result<void> clearDirectory(const std::filesystem::path& path) {
    std::error_code ec;
    std::filesystem::remove_all(path, ec);
    if (ec) {
        return fail<void>(ErrorCode::InternalError, "Could not clear classroom demo directory",
                          pathUtf8(path) + ": " + ec.message());
    }
    std::filesystem::create_directories(path, ec);
    if (ec) {
        return fail<void>(ErrorCode::InternalError, "Could not create classroom demo directory",
                          pathUtf8(path) + ": " + ec.message());
    }
    return success();
}

bool cancelled(const DemoOptions& options) {
    return options.cancelFlag != nullptr && options.cancelFlag->load();
}

void reportProgress(const DemoOptions& options, int completed, int total, const std::string& stage,
                    const std::string& message) {
    if (!options.progress) return;
    DemoProgress progress;
    progress.completed = completed;
    progress.total = total;
    progress.stage = stage;
    progress.message = message;
    options.progress(progress);
}

double triangle(double phase) {
    const double p = std::fmod(phase, 1.0);
    if (p < 0.25) return 4.0 * p;
    if (p < 0.75) return 2.0 - 4.0 * p;
    return 4.0 * p - 4.0;
}

std::string datasetCsv(const std::vector<double>& time,
                       const std::vector<std::vector<double>>& values) {
    std::ostringstream out;
    out << std::setprecision(12);
    out << "time_s,sigma_0p4t_mpa,sigma_0p9t_mpa,sigma_1p0t_mpa,sigma_1p4t_mpa\n";
    for (std::size_t row = 0; row < time.size(); ++row) {
        out << std::fixed << std::setprecision(9) << time[row];
        for (const auto& column : values) {
            out << ',' << column[row];
        }
        out << '\n';
    }
    return out.str();
}

AssessmentConfiguration demoConfiguration(DemoScenario scenario,
                                          const std::filesystem::path& datasetPath) {
    AssessmentConfiguration config;
    config.schema_version = kSchemaVersion;
    config.project_name = "Welded Plate Fatigue - Classroom Demonstration";
    config.assessment_id = demoScenarioId(scenario);
    config.provenance.data_origin = "synthetic";
    config.provenance.solver = "HSA-UQ classroom analytical generator";
    config.provenance.solver_version = "1.0";
    config.provenance.stress_recovery =
        "Analytical quadratic field sigma(xi,t)=a(t)+b(t)*xi+c(t)*xi^2 sampled at "
        "x/t = 0.4, 0.9, 1.0, 1.4";
    config.provenance.git_sha = "classroom-demo";
    config.provenance.source_description =
        "SYNTHETIC ANALYTICAL DEMONSTRATION - NOT FEA OR EXPERIMENTAL DATA. Deterministic "
        "block-program history generated from a quadratic stress field.";
    config.provenance.created_utc = "2026-12-05T00:00:00Z";

    config.geometry.plate_thickness_mm = 30.0;
    config.geometry.hot_spot_type = "a";
    config.geometry.joint_family = "welded_plate";
    config.material.youngs_modulus_gpa = 210.0;
    config.material.poisson_ratio = 0.3;
    config.material.description = "Structural steel (classroom demonstration values)";

    config.stress_history.file = pathUtf8(datasetPath);
    config.stress_history.time_column = "time_s";
    config.stress_history.time_unit = "s";
    config.stress_history.stress_unit = "MPa";
    config.stress_history.representation = HotSpotRepresentation::Sampled;
    config.stress_history.columns = {
        StressColumnMapping{0.4, "sigma_0p4t_mpa"},
        StressColumnMapping{0.9, "sigma_0p9t_mpa"},
        StressColumnMapping{1.0, "sigma_1p0t_mpa"},
        StressColumnMapping{1.4, "sigma_1p4t_mpa"},
    };

    const bool linear = scenario == DemoScenario::LinearVA ||
                        scenario == DemoScenario::LinearCA;
    config.extrapolation.method = linear ? "linear_iiw" : "quadratic_iiw";
    config.extrapolation.reference_distances_ratio =
        linear ? std::vector<double>{0.4, 1.0} : std::vector<double>{0.4, 0.9, 1.4};
    config.extrapolation.rainflow_convention = "thesis_four_point";

    config.sn.fatigue_class_mpa = 90.0;
    config.sn.m1 = 3.0;
    config.sn.m2 = 5.0;
    config.sn.n_c = 2.0e6;
    config.sn.n_knee = 1.0e7;
    config.sn.n_cut = 1.0e8;
    config.sn.convention = demoScenarioConvention(scenario);

    config.thickness_correction.t_ref_mm = 25.0;
    config.thickness_correction.n_t = 0.2;

    config.robustness.enabled = true;
    config.robustness.samples_per_axis = 3;
    config.robustness.intervals = {
        DistanceInterval{0.4, 0.40, 0.50, true},
        DistanceInterval{0.9, 0.85, 0.95, true},
        DistanceInterval{1.0, 0.90, 1.10, true},
        DistanceInterval{1.4, 1.35, 1.40, true},
    };
    config.robustness.notes =
        "Deterministic reference-distance sensitivity on a sampled grid. These are not rigorous "
        "interval bounds and not probabilistic uncertainty propagation.";
    return config;
}

struct ScenarioExecution {
    DemoScenarioResult scenario;
    std::string deterministicAuditSha256;
};

Result<DemoScenarioResult> executeScenario(DemoScenario scenario, const DemoOptions& options,
                                           const StressDataset& dataset,
                                           const std::filesystem::path& datasetPath,
                                           const std::string& datasetSha256,
                                           const std::filesystem::path& runDirectory,
                                           int index) {
    if (cancelled(options)) {
        return fail<DemoScenarioResult>(ErrorCode::InternalError,
                                        "Classroom demonstration cancelled by the user");
    }
    DemoScenarioResult out;
    out.scenario = scenario;
    out.id = demoScenarioId(scenario);
    out.title = demoScenarioTitle(scenario);
    out.runDirectory = runDirectory;
    out.configuration = demoConfiguration(scenario, datasetPath);

    std::error_code ec;
    std::filesystem::create_directories(runDirectory, ec);
    if (ec) {
        return fail<DemoScenarioResult>(ErrorCode::InternalError,
                                        "Could not create demonstration run directory",
                                        pathUtf8(runDirectory) + ": " + ec.message());
    }

    out.configurationPath = runDirectory / "configuration.json";
    const ordered_json configJson = configurationToJson(out.configuration);
    const std::string configText = configJson.dump(2) + "\n";
    if (!writeTextFile(out.configurationPath, configText)) {
        return fail<DemoScenarioResult>(ErrorCode::InternalError,
                                        "Could not write demonstration configuration",
                                        pathUtf8(out.configurationPath));
    }
    auto configHash = sha256FileHex(out.configurationPath);
    if (!configHash) return configHash.error();
    out.configurationSha256 = configHash.value();

    AssessmentService service;
    auto executed = service.run(out.configuration, dataset, pathUtf8(datasetPath),
                                pathUtf8(out.configurationPath), out.configurationSha256,
                                datasetSha256);
    if (!executed) return executed.error();
    out.result = std::move(executed.value());

    out.resultsPath = runDirectory / "results.json";
    auto written = writeJsonFile(out.resultsPath, resultToJson(out.result));
    if (!written) return written.error();
    written = writeResultCsvFiles(out.result, runDirectory);
    if (!written) return written.error();
    written = writeHotSpotHistoryCsv(dataset, out.result, runDirectory);
    if (!written) return written.error();
    auto audit = AuditLogger::write(out.result, runDirectory);
    if (!audit) return audit.error();
    out.deterministicAuditPath = audit.value().deterministic;
    out.volatileAuditPath = audit.value().volatileRecord;

    auto resultsHash = sha256FileHex(out.resultsPath);
    if (!resultsHash) return resultsHash.error();
    out.resultsSha256 = resultsHash.value();
    auto auditHash = sha256FileHex(out.deterministicAuditPath);
    if (!auditHash) return auditHash.error();
    out.deterministicAuditSha256 = auditHash.value();

    try {
        const SNCurve curve(out.configuration.sn);
        out.kneeStressMpa = curve.kneeStressMpa();
        out.cutOffStressMpa = curve.cutOffStressMpa();
    } catch (const std::exception&) {
        out.kneeStressMpa = 0.0;
        out.cutOffStressMpa = 0.0;
    }

    ordered_json metadata = ordered_json::object();
    metadata["schema"] = "hsa-uq-classroom-demo-run/1.0";
    metadata["scenario_id"] = out.id;
    metadata["scenario_title"] = out.title;
    metadata["index"] = index;
    metadata["method"] = out.configuration.extrapolation.method;
    metadata["convention"] = toString(out.configuration.sn.convention);
    metadata["dataset_path"] = pathUtf8(datasetPath);
    metadata["dataset_sha256"] = datasetSha256;
    metadata["configuration_sha256"] = out.configurationSha256;
    metadata["results_sha256"] = out.resultsSha256;
    metadata["deterministic_audit_sha256"] = out.deterministicAuditSha256;
    metadata["hot_spot_range_corrected_mpa"] =
        out.result.primary() == nullptr
            ? 0.0
            : out.result.primary()->pipeline.hot_spot_range_corrected_mpa;
    metadata["damage"] = out.result.primary() == nullptr
                             ? 0.0
                             : out.result.primary()->pipeline.damage.total_damage;
    metadata["banner"] =
        "SYNTHETIC ANALYTICAL DEMONSTRATION - NOT FEA OR EXPERIMENTAL DATA";
    auto metaWrite = writeJsonFile(runDirectory / "scenario.json", metadata);
    if (!metaWrite) return metaWrite.error();

    return ok(std::move(out));
}

void addCheck(DemoValidation& validation, const std::string& id, const std::string& description,
              bool passed, const std::string& expected, const std::string& actual,
              const std::string& notes = {}) {
    DemoValidationCheck check;
    check.id = id;
    check.description = description;
    check.passed = passed;
    check.expected = expected;
    check.actual = actual;
    check.notes = notes;
    validation.checks.push_back(std::move(check));
}

void recount(DemoValidation& validation) {
    validation.passed = 0;
    validation.failed = 0;
    for (const auto& check : validation.checks) {
        if (check.passed) {
            ++validation.passed;
        } else {
            ++validation.failed;
        }
    }
}

double regionCycles(const CycleHistogram& histogram, double lower, double upper) {
    double total = 0.0;
    for (const auto& bin : histogram.bins) {
        const bool aboveLower = bin.range_mpa >= lower - 1e-9;
        const bool belowUpper = upper < 0.0 || bin.range_mpa < upper - 1e-9;
        if (aboveLower && belowUpper) total += bin.cycles;
    }
    return total;
}

bool hasBin(const CycleHistogram& histogram, double range, double mean, double cycles) {
    for (const auto& bin : histogram.bins) {
        if (std::abs(bin.range_mpa - range) <= 1e-9 &&
            std::abs(bin.mean_mpa - mean) <= 1e-9 &&
            std::abs(bin.cycles - cycles) <= 1e-9) {
            return true;
        }
    }
    return false;
}

} // namespace

const char* demoScenarioId(DemoScenario scenario) {
    switch (scenario) {
    case DemoScenario::LinearVA: return "linear_va";
    case DemoScenario::QuadraticVA: return "quadratic_va";
    case DemoScenario::LinearCA: return "linear_ca";
    case DemoScenario::QuadraticCA: return "quadratic_ca";
    }
    return "linear_va";
}

const char* demoScenarioTitle(DemoScenario scenario) {
    switch (scenario) {
    case DemoScenario::LinearVA: return "Linear extrapolation + VA";
    case DemoScenario::QuadraticVA: return "Quadratic extrapolation + VA";
    case DemoScenario::LinearCA: return "Linear extrapolation + CA";
    case DemoScenario::QuadraticCA: return "Quadratic extrapolation + CA";
    }
    return "Linear extrapolation + VA";
}

const char* demoScenarioMethod(DemoScenario scenario) {
    return scenario == DemoScenario::LinearVA || scenario == DemoScenario::LinearCA
               ? "linear_iiw"
               : "quadratic_iiw";
}

FatigueConvention demoScenarioConvention(DemoScenario scenario) {
    return scenario == DemoScenario::LinearCA || scenario == DemoScenario::QuadraticCA
               ? FatigueConvention::ConstantAmplitude
               : FatigueConvention::VariableAmplitude;
}

const DemoScenarioResult* DemoResult::scenario(DemoScenario value) const {
    for (const auto& item : scenarios) {
        if (item.scenario == value) return &item;
    }
    return nullptr;
}

const DemoScenarioResult* DemoResult::scenario(const std::string& id) const {
    for (const auto& item : scenarios) {
        if (item.id == id) return &item;
    }
    return nullptr;
}

double DemoResult::cutOffStressMpa() const {
    const auto* item = scenarios.empty() ? nullptr : &scenarios.front();
    return item == nullptr ? 0.0 : item->cutOffStressMpa;
}

double DemoResult::kneeStressMpa() const {
    const auto* item = scenarios.empty() ? nullptr : &scenarios.front();
    return item == nullptr ? 0.0 : item->kneeStressMpa;
}

Result<StressDataset> ClassroomDemoRunner::buildDataset(std::string* csvOut) {
    // The classroom signal is a block program: eight high-amplitude cycles,
    // ten intermediate cycles and twelve low-amplitude cycles. The blocks are
    // separated by zero crossings so the rainflow count contains ranges below
    // the VA cut-off, between cut-off and knee, and above the knee.
    std::vector<double> time;
    std::vector<std::vector<double>> values(4);
    constexpr double kRatios[4] = {0.4, 0.9, 1.0, 1.4};

    std::size_t globalIndex = 0;
    for (const auto& block : kBlocks) {
        const double samplesExact =
            static_cast<double>(block.cycles) * block.periodS / kTimeStep;
        const auto sampleCount = static_cast<std::size_t>(std::llround(samplesExact));
        for (std::size_t i = 0; i < sampleCount; ++i) {
            const double localTime = static_cast<double>(i) * kTimeStep;
            const double phase = localTime / block.periodS;
            const double a = block.amplitudeMpa * triangle(phase);
            const double b = kBlockB * a;
            const double c = kBlockC * a;
            time.push_back(static_cast<double>(globalIndex) * kTimeStep);
            for (std::size_t ratioIndex = 0; ratioIndex < 4; ++ratioIndex) {
                const double xi = kRatios[ratioIndex];
                values[ratioIndex].push_back(a + b * xi + c * xi * xi);
            }
            ++globalIndex;
        }
    }
    // Close the history at zero so the final block does not leave a spurious
    // residual ramp.
    time.push_back(static_cast<double>(globalIndex) * kTimeStep);
    for (auto& column : values) column.push_back(0.0);

    std::vector<StressDataset::Column> columns;
    const char* names[4] = {"sigma_0p4t_mpa", "sigma_0p9t_mpa", "sigma_1p0t_mpa",
                            "sigma_1p4t_mpa"};
    for (std::size_t i = 0; i < 4; ++i) {
        StressDataset::Column column;
        column.name = names[i];
        column.ratio_to_thickness = kRatios[i];
        column.values_mpa = values[i];
        columns.push_back(std::move(column));
    }

    auto dataset = StressDataset::create(
        time, std::move(columns),
        "Synthetic analytical classroom demonstration (not FEA or experimental data)");
    if (!dataset) return dataset.error();
    if (csvOut != nullptr) *csvOut = datasetCsv(dataset.value().time(), values);
    return dataset;
}

Result<DemoValidation> ClassroomDemoRunner::validate(const DemoResult& demo) {
    DemoValidation validation;

    addCheck(validation, "dataset_columns",
             "Dataset exposes the four IIW reference locations and strictly increasing time",
             demo.dataset.columnCount() == 4 && demo.dataset.sampleCount() > 2000,
             "4 columns at x/t = 0.4, 0.9, 1.0, 1.4; > 2000 samples",
             std::to_string(demo.dataset.columnCount()) + " columns; " +
                 std::to_string(demo.dataset.sampleCount()) + " samples");

    bool columnsMatch = true;
    const double expectedRatios[4] = {0.4, 0.9, 1.0, 1.4};
    for (std::size_t i = 0; i < demo.dataset.columns().size() && i < 4; ++i) {
        if (std::abs(demo.dataset.columns()[i].ratio_to_thickness - expectedRatios[i]) >
            1e-12)
            columnsMatch = false;
    }
    addCheck(validation, "dataset_ratios", "All four reference distances are present",
             columnsMatch, "0.4, 0.9, 1.0, 1.4", columnsMatch ? "matched" : "mismatch");

    {
        RainflowCounter counter(RainflowConvention::ThesisFourPoint);
        const std::vector<double> reversals{0.0, 5.0, -3.0, 4.0, -3.0, 6.0, 0.0};
        auto histogram = counter.countReversals(reversals);
        bool passed = histogram.hasValue();
        std::string actual = "rainflow evaluation failed";
        if (passed) {
            const auto& h = histogram.value();
            passed = h.full_cycle_count == 1 && h.half_cycle_count == 4 &&
                     hasBin(h, 7.0, 0.5, 1.0) && hasBin(h, 5.0, 2.5, 0.5) &&
                     hasBin(h, 8.0, 1.0, 0.5) && hasBin(h, 9.0, 1.5, 0.5) &&
                     hasBin(h, 6.0, 3.0, 0.5);
            std::ostringstream out;
            out << "full=" << h.full_cycle_count << ", half=" << h.half_cycle_count
                << ", total=" << h.total_cycles;
            actual = out.str();
        }
        addCheck(validation, "appendix_a_rainflow",
                 "Appendix A reversal example reproduces one full cycle (range 7, mean 0.5) "
                 "and four residual half-cycles (5, 8, 9, 6)",
                 passed, "full=1, half=4, total=3", actual);
    }

    for (const auto& scenario : demo.scenarios) {
        const auto* primary = scenario.result.primary();
        if (primary == nullptr) {
            addCheck(validation, "scenario_" + scenario.id + "_primary",
                     "Scenario produced a primary method", false, "one method", "none");
            continue;
        }
        const auto& histogram = primary->pipeline.histogram;
        const double below = regionCycles(histogram, -1.0, scenario.cutOffStressMpa);
        const double middle = regionCycles(histogram, scenario.cutOffStressMpa,
                                           scenario.kneeStressMpa);
        const double above = regionCycles(histogram, scenario.kneeStressMpa, -1.0);
        const bool regions = below > 0.0 && middle > 0.0 && above > 0.0;
        std::ostringstream actual;
        actual << "below=" << below << ", between=" << middle << ", above=" << above
               << " MPa-cycles";
        addCheck(validation, "rainflow_regions_" + scenario.id,
                 "Rainflow histogram spans below cut-off, secondary branch and primary branch",
                 regions,
                 "cycles in all three regions (cut-off " +
                     formatNumber(scenario.cutOffStressMpa, 6) + " MPa, knee " +
                     formatNumber(scenario.kneeStressMpa, 6) + " MPa)",
                 actual.str());

        const bool linear = scenario.scenario == DemoScenario::LinearVA ||
                            scenario.scenario == DemoScenario::LinearCA;
        const double expectedRange = linear ? 81.0 : 90.0;
        const double tolerance = 1e-7 * expectedRange;
        const bool rangeOk =
            std::abs(primary->pipeline.hot_spot_range_uncorrected_mpa - expectedRange) <=
            tolerance;
        addCheck(validation, "extrapolation_exact_" + scenario.id,
                 "Extrapolation recovers the analytical hot-spot range",
                 rangeOk, formatNumber(expectedRange, 8) + " MPa (uncorrected)",
                 formatNumber(primary->pipeline.hot_spot_range_uncorrected_mpa, 8) + " MPa");

        const double expectedFactor = std::pow(25.0 / 30.0, 0.2);
        const bool factorOk =
            std::abs(primary->pipeline.thickness_factor - expectedFactor) <= 1e-12;
        addCheck(validation, "thickness_" + scenario.id,
                 "Thickness correction factor matches (t_ref/t)^n_t",
                 factorOk, formatNumber(expectedFactor, 12),
                 formatNumber(primary->pipeline.thickness_factor, 12));

        try {
            const SNCurve curve(scenario.configuration.sn);
            const MinerDamageCalculator calculator;
            const auto recomputed = calculator.compute(histogram, curve);
            const double reference = std::max(1.0, std::abs(recomputed.total_damage));
            const bool consistent =
                std::abs(recomputed.total_damage - primary->pipeline.damage.total_damage) <=
                1e-12 * reference;
            addCheck(validation, "miner_consistency_" + scenario.id,
                     "Miner damage is the bin sum n_i/N_i of the reported histogram",
                     consistent, formatNumber(recomputed.total_damage, 12),
                     formatNumber(primary->pipeline.damage.total_damage, 12));
        } catch (const std::exception&) {
            addCheck(validation, "miner_consistency_" + scenario.id,
                     "Miner damage is the bin sum n_i/N_i of the reported histogram", false,
                     "finite S-N calculation", "S-N construction failed");
        }

        const bool robustnessPresent =
            !scenario.result.robustness.empty() &&
            scenario.result.robustness.front().enabled &&
            !scenario.result.robustness.front().samples.empty() &&
            std::isfinite(scenario.result.robustness.front().sampled_damage_min) &&
            std::isfinite(scenario.result.robustness.front().sampled_damage_max);
        addCheck(validation, "robustness_" + scenario.id,
                 "Deterministic reference-distance robustness study executed",
                 robustnessPresent, "sampled grid with finite damage bounds",
                 robustnessPresent ? "executed" : "unavailable");
    }

    const auto* linearVA = demo.linearVA();
    const auto* quadraticVA = demo.quadraticVA();
    const auto* linearCA = demo.linearCA();
    const auto* quadraticCA = demo.quadraticCA();
    if (linearVA != nullptr && linearCA != nullptr) {
        const double va = linearVA->result.primary() == nullptr
                              ? 0.0
                              : linearVA->result.primary()->pipeline.damage.total_damage;
        const double ca = linearCA->result.primary() == nullptr
                              ? 0.0
                              : linearCA->result.primary()->pipeline.damage.total_damage;
        addCheck(validation, "ca_vs_va_linear",
                 "CA damage does not exceed VA damage for the same linear extrapolation",
                 ca <= va + 1e-15, "D_CA <= D_VA",
                 "D_CA=" + formatNumber(ca, 12) + ", D_VA=" + formatNumber(va, 12));
    }
    if (quadraticVA != nullptr && quadraticCA != nullptr) {
        const double va = quadraticVA->result.primary() == nullptr
                              ? 0.0
                              : quadraticVA->result.primary()->pipeline.damage.total_damage;
        const double ca = quadraticCA->result.primary() == nullptr
                              ? 0.0
                              : quadraticCA->result.primary()->pipeline.damage.total_damage;
        addCheck(validation, "ca_vs_va_quadratic",
                 "CA damage does not exceed VA damage for the same quadratic extrapolation",
                 ca <= va + 1e-15, "D_CA <= D_VA",
                 "D_CA=" + formatNumber(ca, 12) + ", D_VA=" + formatNumber(va, 12));
    }

    recount(validation);
    return ok(std::move(validation));
}

Result<DemoResult> ClassroomDemoRunner::run(const DemoOptions& options) {
    if (options.workspaceRoot.empty()) {
        return fail<DemoResult>(ErrorCode::ConfigurationError,
                                "Classroom demonstration workspace is empty");
    }
    const auto root = std::filesystem::absolute(options.workspaceRoot);
    if (!root.has_parent_path() || root == root.root_path()) {
        return fail<DemoResult>(ErrorCode::ConfigurationError,
                                "Refusing to use an unsafe classroom demonstration workspace",
                                pathUtf8(root));
    }

    DemoResult demo;
    demo.workspaceRoot = root;
    demo.sourceDirectory = root / "source";
    demo.runsDirectory = root / "runs";
    demo.reportsDirectory = root / "reports";
    demo.auditDirectory = root / "audit";
    demo.generatedUtc = utcTimestamp();
    const BuildInfo build = currentBuildInfo("classroom-demo");
    demo.softwareVersion = build.applicationVersion;
    demo.compiler = build.compiler;
    demo.buildType = build.buildType;

    std::error_code ec;
    std::filesystem::create_directories(root, ec);
    for (const auto& directory :
         {demo.sourceDirectory, demo.runsDirectory, demo.reportsDirectory,
          demo.auditDirectory}) {
        auto cleared = clearDirectory(directory);
        if (!cleared) return cleared.error();
    }

    constexpr int kTotalSteps = 8;
    reportProgress(options, 0, kTotalSteps, "prepare",
                   "Preparing isolated classroom demonstration workspace");

    std::string csv;
    auto dataset = buildDataset(&csv);
    if (!dataset) return dataset.error();
    demo.dataset = std::move(dataset.value());
    demo.datasetPath = demo.sourceDirectory / kDatasetFileName;
    if (!writeTextFile(demo.datasetPath, csv)) {
        return fail<DemoResult>(ErrorCode::InternalError,
                                "Could not write the classroom demonstration dataset",
                                pathUtf8(demo.datasetPath));
    }
    auto datasetHash = sha256FileHex(demo.datasetPath);
    if (!datasetHash) return datasetHash.error();
    demo.datasetSha256 = datasetHash.value();

    {
        std::ostringstream readme;
        readme << "HSA-UQ CLASSROOM DEMONSTRATION SOURCE\n"
               << "====================================\n\n"
               << "File: " << kDatasetFileName << "\n"
               << "SHA-256: " << demo.datasetSha256 << "\n"
               << "Samples: " << demo.dataset.sampleCount() << "\n\n"
               << "This is a deterministic synthetic analytical dataset. It is NOT finite-element\n"
               << "data and NOT experimental evidence.\n\n"
               << "Stress field: sigma(xi,t) = a(t) + b(t)*xi + c(t)*xi^2\n"
               << "  xi = x/t = 0.4, 0.9, 1.0, 1.4\n"
               << "  b(t) = 0.15 a(t), c(t) = 0.25 a(t)\n"
               << "  a(t) is a block-program triangle wave:\n"
               << "    8 cycles at +/-45 MPa, 10 cycles at +/-21 MPa, 12 cycles at +/-12 MPa.\n"
               << "  The blocks deliberately populate the S-N regions below the VA cut-off,\n"
               << "  between cut-off and knee, and above the knee. The database is regenerated\n"
               << "  from the same formula on every run; the CSV is a reproducibility artifact.\n";
        if (!writeTextFile(demo.sourceDirectory / "README.txt", readme.str())) {
            return fail<DemoResult>(ErrorCode::InternalError,
                                    "Could not write the classroom demonstration source note");
        }
    }

    reportProgress(options, 1, kTotalSteps, "dataset",
                   "Generated deterministic analytical dataset");

    const DemoScenario scenarios[] = {DemoScenario::LinearVA, DemoScenario::QuadraticVA,
                                      DemoScenario::LinearCA, DemoScenario::QuadraticCA};
    int step = 1;
    for (std::size_t index = 0; index < 4; ++index) {
        if (cancelled(options)) {
            return fail<DemoResult>(ErrorCode::InternalError,
                                    "Classroom demonstration cancelled by the user");
        }
        char runName[32] = {};
        std::snprintf(runName, sizeof(runName), "run_%03zu",
                      static_cast<std::size_t>(index + 1));
        const auto runDirectory = demo.runsDirectory / runName;
        auto executed = executeScenario(scenarios[index], options, demo.dataset,
                                        demo.datasetPath, demo.datasetSha256, runDirectory,
                                        static_cast<int>(index + 1));
        if (!executed) return executed.error();
        demo.scenarios.push_back(std::move(executed.value()));
        ++step;
        reportProgress(options, step, kTotalSteps, "assessment",
                       std::string("Completed ") + demoScenarioTitle(scenarios[index]));
    }

    auto validation = validate(demo);
    if (!validation) return validation.error();
    demo.validation = std::move(validation.value());

    if (options.runDeterminismCheck && demo.linearVA() != nullptr) {
        const auto& reference = *demo.linearVA();
        AssessmentService service;
        auto repeated = service.run(reference.configuration, demo.dataset,
                                    pathUtf8(demo.datasetPath),
                                    pathUtf8(reference.configurationPath),
                                    reference.configurationSha256, demo.datasetSha256);
        bool deterministic = repeated.hasValue();
        std::string actual = "re-execution failed";
        if (deterministic) {
            const auto* primary = repeated.value().primary();
            const auto* original = reference.result.primary();
            if (primary == nullptr || original == nullptr) {
                deterministic = false;
                actual = "missing primary method";
            } else {
                deterministic =
                    primary->pipeline.hot_spot_corrected_mpa ==
                        original->pipeline.hot_spot_corrected_mpa &&
                    primary->pipeline.histogram.total_cycles ==
                        original->pipeline.histogram.total_cycles &&
                    primary->pipeline.damage.total_damage ==
                        original->pipeline.damage.total_damage;
                actual = deterministic ? "identical in-process re-execution"
                                       : "re-execution produced different values";
            }
        }
        addCheck(demo.validation, "determinism_recheck",
                 "A second in-process run reproduces the linear+VA hot-spot history and damage",
                 deterministic, "bit-identical on the same binary and platform", actual,
                 "No clocks or random values participate in the computational pipeline.");
        recount(demo.validation);
    }

    reportProgress(options, 7, kTotalSteps, "validation",
                   "Validated analytical expectations and rainflow regions");

    if (cancelled(options)) {
        return fail<DemoResult>(ErrorCode::InternalError,
                                "Classroom demonstration cancelled by the user");
    }

    demo.reportPath = demo.reportsDirectory / kReportFileName;
    if (options.writeReport) {
        auto report = generateClassroomDemoReport(demo, options.plotlyScriptPath,
                                                  demo.reportPath);
        if (!report) return report.error();
        demo.reportPath = report.value();
        auto reportHash = sha256FileHex(demo.reportPath);
        if (!reportHash) return reportHash.error();
        demo.reportSha256 = reportHash.value();
    } else {
        demo.warnings.push_back("HTML report generation was disabled for this run.");
    }

    reportProgress(options, 8, kTotalSteps, "report",
                   "Wrote offline report and audit manifest");

    ordered_json manifest = ordered_json::object();
    manifest["schema"] = "hsa-uq-classroom-demo/1.0";
    manifest["banner"] =
        "SYNTHETIC ANALYTICAL DEMONSTRATION - NOT FEA OR EXPERIMENTAL DATA";
    manifest["generated_utc"] = demo.generatedUtc;
    manifest["software"] = ordered_json{{"name", kApplicationName},
                                        {"version", demo.softwareVersion},
                                        {"compiler", demo.compiler},
                                        {"build_type", demo.buildType},
                                        {"standard", kBuildStandard}};
    manifest["workspace_root"] = pathUtf8(demo.workspaceRoot);
    manifest["dataset"] = ordered_json{
        {"path", pathUtf8(demo.datasetPath)},
        {"sha256", demo.datasetSha256},
        {"samples", demo.dataset.sampleCount()},
        {"columns", ordered_json::array()},
        {"provenance",
         "Deterministic synthetic analytical quadratic field. Not FEA. Not experimental."}};
    for (const auto& column : demo.dataset.columns()) {
        manifest["dataset"]["columns"].push_back(ordered_json{
            {"name", column.name}, {"ratio_to_thickness", column.ratio_to_thickness}});
    }
    ordered_json scenarioArray = ordered_json::array();
    for (const auto& scenario : demo.scenarios) {
        const auto* primary = scenario.result.primary();
        ordered_json item = ordered_json::object();
        item["id"] = scenario.id;
        item["title"] = scenario.title;
        item["method"] = scenario.configuration.extrapolation.method;
        item["convention"] = toString(scenario.configuration.sn.convention);
        item["run_directory"] = pathUtf8(scenario.runDirectory);
        item["configuration"] = pathUtf8(scenario.configurationPath);
        item["results"] = pathUtf8(scenario.resultsPath);
        item["deterministic_audit"] = pathUtf8(scenario.deterministicAuditPath);
        item["volatile_audit"] = pathUtf8(scenario.volatileAuditPath);
        item["configuration_sha256"] = scenario.configurationSha256;
        item["results_sha256"] = scenario.resultsSha256;
        item["deterministic_audit_sha256"] = scenario.deterministicAuditSha256;
        item["knee_stress_mpa"] = scenario.kneeStressMpa;
        item["cut_off_stress_mpa"] = scenario.cutOffStressMpa;
        if (primary != nullptr) {
            item["hot_spot_range_uncorrected_mpa"] =
                primary->pipeline.hot_spot_range_uncorrected_mpa;
            item["hot_spot_range_corrected_mpa"] =
                primary->pipeline.hot_spot_range_corrected_mpa;
            item["max_hot_spot_corrected_mpa"] =
                primary->pipeline.max_hot_spot_corrected_mpa;
            item["min_hot_spot_corrected_mpa"] =
                primary->pipeline.min_hot_spot_corrected_mpa;
            item["thickness_factor"] = primary->pipeline.thickness_factor;
            item["total_cycles"] = primary->pipeline.histogram.total_cycles;
            item["full_cycles"] = primary->pipeline.histogram.full_cycle_count;
            item["half_cycles"] = primary->pipeline.histogram.half_cycle_count;
            item["damage"] = primary->pipeline.damage.total_damage;
            item["below_cut_off_cycles"] = primary->pipeline.damage.cycles_below_cutoff;
            item["critical"] = primary->pipeline.damage.critical;
        }
        if (!scenario.result.robustness.empty()) {
            const auto& study = scenario.result.robustness.front();
            item["robustness"] = ordered_json{
                {"samples", study.samples.size()},
                {"sampled_damage_min", study.sampled_damage_min},
                {"sampled_damage_max", study.sampled_damage_max},
                {"corner_damage_min", study.corner_damage_min},
                {"corner_damage_max", study.corner_damage_max},
                {"sampled_stress_range_min_mpa", study.sampled_stress_range_min},
                {"sampled_stress_range_max_mpa", study.sampled_stress_range_max},
                {"stress_containment_ok", study.stress_containment_ok},
                {"damage_containment_ok", study.damage_containment_ok},
                {"nominal_inside_sampled_damage", study.nominal_inside_sampled_damage},
                {"note",
                 "Sampled deterministic sensitivity. Not a rigorous interval bound and not "
                 "probabilistic uncertainty."}};
        }
        scenarioArray.push_back(std::move(item));
    }
    manifest["scenarios"] = std::move(scenarioArray);
    ordered_json checks = ordered_json::array();
    for (const auto& check : demo.validation.checks) {
        checks.push_back(ordered_json{{"id", check.id},
                                      {"description", check.description},
                                      {"passed", check.passed},
                                      {"expected", check.expected},
                                      {"actual", check.actual},
                                      {"notes", check.notes}});
    }
    manifest["validation"] = ordered_json{{"passed", demo.validation.passed},
                                          {"failed", demo.validation.failed},
                                          {"all_passed", demo.validation.allPassed()},
                                          {"checks", std::move(checks)}};
    manifest["report"] = ordered_json{{"path", pathUtf8(demo.reportPath)},
                                      {"sha256", demo.reportSha256}};

    // --- Real FEA mesh study: run Gmsh + CalculiX, parse FRD results ---
    ordered_json feaStudy = ordered_json::object();
    feaStudy["status"] = "not_available";
    feaStudy["note"] = "Gmsh or CalculiX not available in this environment";

    try {
        hsa::FEAExecutionService feaSvc;
        if (feaSvc.mesherAvailable() && feaSvc.solverAvailable()) {
            // Find candidate input decks (prefer the repo-root fillet model)
            std::vector<std::string> inpCandidates = {
                std::string(HSA_UQ_SOURCE_DIR) + "/plate_fillet_0.5.inp",
                std::string(HSA_UQ_SOURCE_DIR) + "/plate_nofillet_0.5.inp",
                std::string(HSA_UQ_SOURCE_DIR) + "/fea/plate_fillet_0.5.inp",
            };

            std::filesystem::path chosenInp;
            for (const auto& cand : inpCandidates) {
                if (std::filesystem::exists(cand)) {
                    chosenInp = cand;
                    break;
                }
            }

            if (!chosenInp.empty()) {
                hsa::FEARun run;
                run.mesh = hsa::FEMeshDensity::Medium;
                run.with_fillet = true;
                run.method = "linear";
                run.distance = "nominal";
                run.status = hsa::FEAStatus::Pending;

                auto calcResult = feaSvc.runCalculix(chosenInp, run);
                if (calcResult && calcResult.value().status == hsa::FEAStatus::Completed) {
                    auto& solved = calcResult.value();
                    auto parseResult = feaSvc.parseFrdFull(solved.frd_path);
                    if (parseResult) {
                        const auto& data = parseResult.value();
                        feaStudy["status"] = "completed";
                        feaStudy["solver"] = solved.solver;
                        feaStudy["solver_version"] = solved.solver_version;
                        feaStudy["inp_file"] = pathUtf8(chosenInp);
                        feaStudy["frd_file"] = pathUtf8(solved.frd_path);
                        feaStudy["node_count"] = static_cast<int>(data.nodeCount());
                        feaStudy["element_count"] = static_cast<int>(data.elementCount());
                        feaStudy["displacement_count"] = static_cast<int>(data.displacementCount());
                        feaStudy["stress_count"] = static_cast<int>(data.stressCount());
                        if (data.hasStress()) {
                            feaStudy["von_mises_min_mpa"] = data.stressMinVonMises();
                            feaStudy["von_mises_max_mpa"] = data.stressMaxVonMises();
                        }
                        if (data.hasDisplacements()) {
                            feaStudy["max_displacement_mm"] = data.displacementMaxMagnitude();
                        }
                        feaStudy["ccx_exit_code"] = solved.ccx_exit_code;
                        feaStudy["mesh_study_type"] = "real_calculix_c3d20";
                    } else {
                        feaStudy["status"] = "parse_failed";
                        feaStudy["error"] = parseResult.error().message;
                    }
                } else {
                    feaStudy["status"] = "solve_failed";
                    if (calcResult) {
                        feaStudy["ccx_exit_code"] = calcResult.value().ccx_exit_code;
                    }
                }
            } else {
                feaStudy["note"] = "No CalculiX input deck found in candidate paths";
            }
        } else {
            if (!feaSvc.mesherAvailable())
                feaStudy["note"] = "Gmsh mesher not available";
            if (!feaSvc.solverAvailable())
                feaStudy["note"] = "CalculiX solver not available";
        }
    } catch (const std::exception& e) {
        feaStudy["status"] = "error";
        feaStudy["error"] = e.what();
    }
    manifest["fea_mesh_study"] = std::move(feaStudy);
    manifest["scientific_guardrails"] = ordered_json::array(
        {"Synthetic analytical input, not finite-element or experimental evidence.",
         "Miner damage D >= 1 is a codified design index, not a universal physical threshold.",
         "Robustness bounds are sampled sensitivity ranges, not rigorous interval bounds.",
         "The demonstration does not implement a general FEA solver or weld-root assessment."});

    demo.manifestPath = demo.auditDirectory / "demo_manifest.json";
    auto manifestWrite = writeJsonFile(demo.manifestPath, manifest);
    if (!manifestWrite) return manifestWrite.error();
    auto manifestHash = sha256FileHex(demo.manifestPath);
    if (!manifestHash) return manifestHash.error();
    demo.manifestSha256 = manifestHash.value();

    demo.validationPath = demo.auditDirectory / "demo_validation.json";
    ordered_json validationDocument = ordered_json::object();
    validationDocument["schema"] = "hsa-uq-classroom-demo-validation/1.0";
    validationDocument["banner"] =
        "SYNTHETIC ANALYTICAL DEMONSTRATION - NOT FEA OR EXPERIMENTAL DATA";
    validationDocument["generated_utc"] = demo.generatedUtc;
    validationDocument["passed"] = demo.validation.passed;
    validationDocument["failed"] = demo.validation.failed;
    ordered_json validationChecks = ordered_json::array();
    for (const auto& check : demo.validation.checks) {
        validationChecks.push_back(ordered_json{{"id", check.id},
                                                {"description", check.description},
                                                {"passed", check.passed},
                                                {"expected", check.expected},
                                                {"actual", check.actual},
                                                {"notes", check.notes}});
    }
    validationDocument["checks"] = std::move(validationChecks);
    auto validationWrite = writeJsonFile(demo.validationPath, validationDocument);
    if (!validationWrite) return validationWrite.error();

    if (!demo.validation.allPassed()) {
        demo.warnings.push_back(
            "One or more classroom demonstration checks did not pass. Review "
            "audit/demo_validation.json before presenting the results.");
    }

    reportProgress(options, kTotalSteps, kTotalSteps, "complete",
                   "Classroom demonstration complete");
    return ok(std::move(demo));
}

} // namespace hsa
