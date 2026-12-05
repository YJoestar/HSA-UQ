#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "hsa/assessment.hpp"
#include "hsa/configuration.hpp"
#include "hsa/configuration_json.hpp"
#include "hsa/csv_io.hpp"
#include "hsa/damage.hpp"
#include "hsa/extrapolation.hpp"
#include "hsa/pipeline.hpp"
#include "hsa/rainflow.hpp"
#include "hsa/report.hpp"
#include "hsa/repositories.hpp"
#include "hsa/result.hpp"
#include "hsa/robustness.hpp"
#include "hsa/serialization.hpp"
#include "hsa/sn_curve.hpp"
#include "hsa/stress_history.hpp"
#include "hsa/thickness.hpp"
#include "hsa/verification.hpp"

#include <nlohmann/json.hpp>

using namespace hsa;
using json = nlohmann::json;
namespace fs = std::filesystem;

namespace {

struct Rng {
    explicit Rng(uint64_t seed) : eng(seed) {}
    std::mt19937_64 eng;
    double uniform(double lo, double hi) {
        std::uniform_real_distribution<double> d(lo, hi);
        return d(eng);
    }
    int uniformInt(int lo, int hi) {
        std::uniform_int_distribution<int> d(lo, hi);
        return d(eng);
    }
    bool coin(double p = 0.5) { return uniform(0.0, 1.0) < p; }
};

struct ConfigLevels {
    std::string extrapolation;
    std::string convention;
    std::string thickness;
    std::string inputType;
    std::string stressBehavior;
    std::string datasetSize;
};

static const std::vector<std::string> kExtrapolation = {
    "linear_iiw", "quadratic_iiw", "comparison"};
static const std::vector<std::string> kConvention = {"CA", "VA"};
static const std::vector<std::string> kThickness = {"below", "equal", "above"};
static const std::vector<std::string> kInputType = {"sampled"};
static const std::vector<std::string> kStressBehavior = {
    "constant", "monotonic", "cyclic", "irregular"};
static const std::vector<std::string> kDatasetSize = {"tiny", "small",
                                                      "medium", "large"};

struct PairwiseCover {
    std::vector<ConfigLevels> configs;
    std::vector<std::vector<bool>> covered;

    PairwiseCover() {
        covered.resize(6);
        covered[0].resize(kExtrapolation.size(), false);
        covered[1].resize(kConvention.size(), false);
        covered[2].resize(kThickness.size(), false);
        covered[3].resize(kInputType.size(), false);
        covered[4].resize(kStressBehavior.size(), false);
        covered[5].resize(kDatasetSize.size(), false);
    }

    bool coversNewPair(const ConfigLevels& c) const {
        auto idx = [&](const std::vector<std::string>& v,
                       const std::string& val) -> int {
            for (size_t i = 0; i < v.size(); ++i)
                if (v[i] == val) return (int)i;
            return -1;
        };
        bool newPair = false;
        if (!covered[0][idx(kExtrapolation, c.extrapolation)]) newPair = true;
        if (!covered[1][idx(kConvention, c.convention)]) newPair = true;
        if (!covered[2][idx(kThickness, c.thickness)]) newPair = true;
        if (!covered[3][idx(kInputType, c.inputType)]) newPair = true;
        if (!covered[4][idx(kStressBehavior, c.stressBehavior)])
            newPair = true;
        if (!covered[5][idx(kDatasetSize, c.datasetSize)]) newPair = true;
        return newPair;
    }

    void markCovered(const ConfigLevels& c) {
        auto idx = [&](const std::vector<std::string>& v,
                       const std::string& val) -> int {
            for (size_t i = 0; i < v.size(); ++i)
                if (v[i] == val) return (int)i;
            return -1;
        };
        covered[0][idx(kExtrapolation, c.extrapolation)] = true;
        covered[1][idx(kConvention, c.convention)] = true;
        covered[2][idx(kThickness, c.thickness)] = true;
        covered[3][idx(kInputType, c.inputType)] = true;
        covered[4][idx(kStressBehavior, c.stressBehavior)] = true;
        covered[5][idx(kDatasetSize, c.datasetSize)] = true;
    }

    bool allCovered() const {
        for (auto& v : covered)
            for (bool b : v)
                if (!b) return false;
        return true;
    }
};

static std::vector<ConfigLevels> generatePairwiseConfigs(Rng& rng) {
    PairwiseCover cover;
    std::vector<ConfigLevels> result;

    for (const auto& e : kExtrapolation)
        for (const auto& c : kConvention)
            for (const auto& t : kThickness)
                for (const auto& i : kInputType)
                    for (const auto& s : kStressBehavior)
                        for (const auto& d : kDatasetSize) {
                            ConfigLevels cl{e, c, t, i, s, d};
                            if (cover.coversNewPair(cl)) {
                                cover.markCovered(cl);
                                result.push_back(cl);
                            }
                        }

    int attempts = 0;
    while (!cover.allCovered() && attempts < 10000) {
        ConfigLevels cl;
        cl.extrapolation =
            kExtrapolation[rng.uniformInt(0, (int)kExtrapolation.size() - 1)];
        cl.convention =
            kConvention[rng.uniformInt(0, (int)kConvention.size() - 1)];
        cl.thickness =
            kThickness[rng.uniformInt(0, (int)kThickness.size() - 1)];
        cl.inputType =
            kInputType[rng.uniformInt(0, (int)kInputType.size() - 1)];
        cl.stressBehavior = kStressBehavior[rng.uniformInt(
            0, (int)kStressBehavior.size() - 1)];
        cl.datasetSize =
            kDatasetSize[rng.uniformInt(0, (int)kDatasetSize.size() - 1)];
        if (cover.coversNewPair(cl)) {
            cover.markCovered(cl);
            result.push_back(cl);
        }
        ++attempts;
    }
    return result;
}

static std::string buildCsvForBehavior(const std::string& behavior,
                                       const std::string& size, Rng& rng) {
    int nSamples = 20;
    if (size == "tiny") nSamples = 10;
    else if (size == "small") nSamples = 50;
    else if (size == "medium") nSamples = 200;
    else if (size == "large") nSamples = 1000;

    std::ostringstream os;
    os << "time_s,s04,s09,s10,s14\n";
    double t = 0.0;
    double base = rng.uniform(-50, 50);
    double amp = rng.uniform(10, 200);
    double freq = rng.uniform(0.05, 2.0);
    for (int i = 0; i < nSamples; ++i) {
        double hs;
        if (behavior == "constant") {
            hs = base;
        } else if (behavior == "monotonic") {
            hs = base + i * 0.5;
        } else if (behavior == "cyclic") {
            hs = base + amp * std::sin(freq * i * 0.2);
        } else { // irregular
            hs = base + amp * std::sin(freq * i * 0.2) +
                 rng.uniform(-20, 20);
        }
        double b1 = rng.uniform(-10, 10);
        double b2 = rng.uniform(-2, 2);
        auto f = [&](double x) { return hs + b1 * x + b2 * x * x; };
        os << std::setprecision(10) << t << "," << f(0.4) << "," << f(0.9)
           << "," << f(1.0) << "," << f(1.4) << "\n";
        t += 0.05;
    }
    return os.str();
}

static void runOneCombination(const ConfigLevels& cl, const fs::path& tmpDir,
                              Rng& rng, std::ostream& log,
                              int& passed_count, int& failed_count) {
    std::string csvContent =
        buildCsvForBehavior(cl.stressBehavior, cl.datasetSize, rng);
    fs::path csvPath = tmpDir / ("comb_" + std::to_string(rng.eng()) + ".csv");
    std::ofstream ocsv(csvPath);
    ocsv << csvContent;
    ocsv.close();

    json cfg;
    cfg["schema_version"] = "1.0";
    cfg["project"] = {{"name", "Comb"}, {"assessment_id", "comb"}};
    cfg["provenance"] = {{"data_origin", "synthetic"},
                         {"solver", "qa"},
                         {"solver_version", "1.0"},
                         {"stress_recovery", "synthetic"},
                         {"git_sha", "qa"},
                         {"source_description", "qa"}};
    cfg["geometry"] = {{"plate_thickness_mm", 30.0},
                       {"hot_spot_type", "a"},
                       {"joint_family", "welded_plate"}};
    cfg["material"] = {{"youngs_modulus_GPa", 210.0},
                       {"poisson_ratio", 0.3},
                       {"description", "steel"}};
    cfg["stress_history"] = {
        {"file", csvPath.string()},
        {"time_column", "time_s"},
        {"time_unit", "s"},
        {"stress_unit", "MPa"},
        {"representation", "sampled"},
        {"columns",
         {{"0.4", "s04"}, {"0.9", "s09"}, {"1.0", "s10"}, {"1.4", "s14"}}}};
    cfg["extrapolation"] = {
        {"method", cl.extrapolation},
        {"reference_distances_ratio",
         (cl.extrapolation == "linear_iiw") ? json::array({0.4, 1.0})
                                            : (cl.extrapolation ==
                                               "quadratic_iiw"
                                                   ? json::array({0.4, 0.9, 1.4})
                                                   : json::array({0.4, 0.9, 1.0,
                                                                  1.4}))},
        {"rainflow_convention", "thesis_four_point"}};
    cfg["s_n"] = {
        {"fatigue_class_mpa", 90.0},
        {"m1", 3.0},
        {"m2", 5.0},
        {"N_C", 2000000.0},
        {"N_knee", 10000000.0},
        {"N_cut", 100000000.0},
        {"convention", cl.convention}};
    double tRef = 25.0;
    double plateT = 30.0;
    if (cl.thickness == "below") plateT = 20.0;
    else if (cl.thickness == "above") plateT = 40.0;
    cfg["thickness_correction"] = {{"t_ref_mm", tRef}, {"n_t", 0.2}};
    cfg["robustness"] = {{"enabled", false},
                         {"samples_per_axis", 3},
                         {"notes", "comb"},
                         {"intervals", json::array()}};

    fs::path cfgPath = csvPath;
    cfgPath.replace_extension(".json");
    std::ofstream ocfg(cfgPath);
    ocfg << cfg.dump(2);
    ocfg.close();

    auto loaded = loadConfigurationFile(cfgPath);
    if (!loaded.hasValue()) {
        log << "FAIL: " << cl.extrapolation << "/" << cl.convention << "/"
            << cl.thickness << " config load failed: "
            << loaded.error().message << "\n";
        ++failed_count;
        return;
    }

    auto table = loadCsvFile(loaded.value().datasetPath);
    if (!table.hasValue()) {
        log << "FAIL: " << cl.extrapolation << "/" << cl.convention << "/"
            << cl.thickness << " CSV load failed: "
            << table.error().message << "\n";
        ++failed_count;
        return;
    }

    auto ds = buildStressDataset(table.value(),
                                 loaded.value().config.stress_history,
                                 loaded.value().datasetPath.string());
    if (!ds.hasValue()) {
        log << "FAIL: " << cl.extrapolation << "/" << cl.convention << "/"
            << cl.thickness << " dataset build failed: "
            << ds.error().message << "\n";
        ++failed_count;
        return;
    }

    AssessmentService svc;
    auto res = svc.run(loaded.value().config, ds.value(),
                       loaded.value().datasetPath.string(), cfgPath.string(),
                       "cfgsha", "datasha");
    if (!res.hasValue()) {
        log << "FAIL: " << cl.extrapolation << "/" << cl.convention << "/"
            << cl.thickness << " assessment run failed: "
            << res.error().message << "\n";
        ++failed_count;
        return;
    }

    const auto& ar = res.value();
    if (ar.primary() == nullptr) {
        log << "FAIL: " << cl.extrapolation << "/" << cl.convention << "/"
            << cl.thickness << " no primary method\n";
        ++failed_count;
        return;
    }

    bool config_ok = true;
    for (const auto& m : ar.methods) {
        if (!std::isfinite(m.pipeline.damage.total_damage)) {
            log << "FAIL: " << cl.extrapolation << "/" << cl.convention << "/"
                << cl.thickness << " damage not finite\n";
            config_ok = false;
        }
        if (m.pipeline.damage.total_damage < 0.0) {
            log << "FAIL: " << cl.extrapolation << "/" << cl.convention << "/"
                << cl.thickness << " damage negative\n";
            config_ok = false;
        }
        if (!std::isfinite(m.pipeline.hot_spot_range_corrected_mpa)) {
            log << "FAIL: " << cl.extrapolation << "/" << cl.convention << "/"
                << cl.thickness << " range not finite\n";
            config_ok = false;
        }
        if (m.pipeline.hot_spot_range_corrected_mpa < -1e-9) {
            log << "FAIL: " << cl.extrapolation << "/" << cl.convention << "/"
                << cl.thickness << " range negative\n";
            config_ok = false;
        }
        if (m.pipeline.histogram.total_cycles < 0.0) {
            log << "FAIL: " << cl.extrapolation << "/" << cl.convention << "/"
                << cl.thickness << " cycles negative\n";
            config_ok = false;
        }
    }

    auto res2 = svc.run(loaded.value().config, ds.value(),
                        loaded.value().datasetPath.string(), cfgPath.string(),
                        "cfgsha", "datasha");
    if (!res2.hasValue()) {
        log << "FAIL: " << cl.extrapolation << "/" << cl.convention << "/"
            << cl.thickness << " second run failed: "
            << res2.error().message << "\n";
        ++failed_count;
        return;
    }
    if (res2.value().primary() != nullptr && ar.primary() != nullptr) {
        double d1 = ar.primary()->pipeline.damage.total_damage;
        double d2 = res2.value().primary()->pipeline.damage.total_damage;
        if (std::abs(d1 - d2) > 1e-12) {
            log << "FAIL: " << cl.extrapolation << "/" << cl.convention << "/"
                << cl.thickness << " non-deterministic damage: " << d1
                << " vs " << d2 << "\n";
            ++failed_count;
            return;
        }
    }

    log << "PASS: " << cl.extrapolation << "/" << cl.convention << "/"
        << cl.thickness << "/" << cl.stressBehavior << "/"
        << cl.datasetSize << "\n";
    ++passed_count;
}

TEST(CombinatorialConfig, PairwiseThreeWayCoverage) {
    Rng rng(0x48534155ULL);
    fs::path tmpDir = fs::temp_directory_path() / "hsa_comb_qa";
    std::error_code ec;
    fs::remove_all(tmpDir, ec);
    fs::create_directories(tmpDir);

    std::vector<ConfigLevels> configs = generatePairwiseConfigs(rng);
    std::cout << "\n[Combinatorial] Generated " << configs.size()
              << " pairwise-covering configurations\n";

    int passed = 0, failed = 0;
    std::ostringstream log;

    for (size_t i = 0; i < configs.size(); ++i) {
        runOneCombination(configs[i], tmpDir, rng, log, passed, failed);
    }

    fs::remove_all(tmpDir, ec);

    std::cout << log.str();
    std::cout << "[Combinatorial] passed=" << passed << " failed=" << failed
              << "\n";
    EXPECT_EQ(failed, 0) << "Some combinatorial configurations failed";
    EXPECT_GT(configs.size(), 0) << "Expected at least one configuration";
}

} // namespace
