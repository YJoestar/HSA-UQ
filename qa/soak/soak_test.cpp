
#include <gtest/gtest.h>

#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <thread>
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

// ---------------------------------------------------------------------------
// Short soak: 1000 consecutive successful assessments
// ---------------------------------------------------------------------------
TEST(SoakTest, ThousandConsecutiveAssessments) {
    Rng rng(0x48534155ULL);
    fs::path tmpDir = fs::temp_directory_path() / "hsa_soak_qa";
    std::error_code ec;
    fs::remove_all(tmpDir, ec);
    fs::create_directories(tmpDir);

    int passed = 0, failed = 0;
    auto t0 = std::chrono::steady_clock::now();

    for (int i = 0; i < 1000; ++i) {
        uint64_t seed = rng.eng();
        Rng sr(seed);
        fs::path csvDir;
        try {
            int n = sr.uniformInt(10, 500);
            csvDir = tmpDir / ("soak_" + std::to_string(i));
            fs::create_directories(csvDir);
            std::ofstream o(csvDir / "data.csv");
            o << "time_s,s04,s09,s10,s14\n";
            double t = 0.0;
            double base = sr.uniform(-50, 50);
            double amp = sr.uniform(10, 200);
            double freq = sr.uniform(0.05, 2.0);
            for (int k = 0; k < n; ++k) {
                double hs = base + amp * std::sin(freq * k * 0.2);
                double b1 = sr.uniform(-10, 10);
                double b2 = sr.uniform(-2, 2);
                auto f = [&](double x) { return hs + b1 * x + b2 * x * x; };
                o << std::setprecision(10) << t << "," << f(0.4) << ","
                  << f(0.9) << "," << f(1.0) << "," << f(1.4) << "\n";
                t += 0.05;
            }
            o.close();

            json cfg;
            cfg["schema_version"] = "1.0";
            cfg["project"] = {{"name", "Soak"}, {"assessment_id", "soak"}};
            cfg["provenance"] = {
                {"data_origin", "synthetic"}, {"solver", "qa"},
                {"solver_version", "1.0"}, {"stress_recovery", "synthetic"},
                {"git_sha", "qa"}, {"source_description", "qa"}};
            cfg["geometry"] = {{"plate_thickness_mm", 30.0},
                               {"hot_spot_type", "a"},
                               {"joint_family", "welded_plate"}};
            cfg["material"] = {{"youngs_modulus_GPa", 210.0},
                               {"poisson_ratio", 0.3}};
            cfg["stress_history"] = {
                {"file", "data.csv"},
                {"time_column", "time_s"},
                {"time_unit", "s"},
                {"stress_unit", "MPa"},
                {"representation", "sampled"},
                {"columns",
                 {{"0.4", "s04"}, {"0.9", "s09"}, {"1.0", "s10"},
                  {"1.4", "s14"}}}};
            cfg["extrapolation"] = {
                {"method", "comparison"},
                {"reference_distances_ratio",
                 json::array({0.4, 0.9, 1.0, 1.4})},
                {"rainflow_convention", "thesis_four_point"}};
            cfg["s_n"] = {
                {"fatigue_class_mpa", 90.0},
                {"m1", 3.0},
                {"m2", 5.0},
                {"N_C", 2000000.0},
                {"N_knee", 10000000.0},
                {"N_cut", 100000000.0},
                {"convention", "VA"}};
            cfg["thickness_correction"] = {{"t_ref_mm", 25.0}, {"n_t", 0.2}};
            cfg["robustness"] = {{"enabled", false},
                                 {"samples_per_axis", 3},
                                 {"notes", "soak"},
                                 {"intervals", json::array()}};

            fs::path cfgPath = csvDir / "assessment.json";
            std::ofstream ocfg(cfgPath);
            ocfg << cfg.dump(2);
            ocfg.close();

            auto loaded = loadConfigurationFile(cfgPath);
            EXPECT_TRUE(loaded.hasValue()) << "Config load failed at iter " << i;

            auto table = loadCsvFile(loaded.value().datasetPath);
            EXPECT_TRUE(table.hasValue()) << "CSV load failed at iter " << i;

            auto ds = buildStressDataset(table.value(),
                                         loaded.value().config.stress_history,
                                         loaded.value().datasetPath.string());
            EXPECT_TRUE(ds.hasValue()) << "Dataset build failed at iter " << i;

            AssessmentService svc;
            auto res = svc.run(loaded.value().config, ds.value(),
                               loaded.value().datasetPath.string(),
                               cfgPath.string(), "cfgsha", "datasha");
            EXPECT_TRUE(res.hasValue()) << "Assessment failed at iter " << i;

            const AssessmentResult* ar = nullptr;
            if (res) {
                ar = &res.value();
                EXPECT_TRUE(std::isfinite(ar->primary()->pipeline.damage.total_damage));
                EXPECT_GE(ar->primary()->pipeline.damage.total_damage, 0.0);
            }

            // Determinism check on every 10th iteration
            if (i % 10 == 0 && res && ar) {
                auto res2 = svc.run(loaded.value().config, ds.value(),
                                    loaded.value().datasetPath.string(),
                                    cfgPath.string(), "cfgsha", "datasha");
                EXPECT_TRUE(res2.hasValue());
                if (res2) {
                    EXPECT_NEAR(
                        res2.value().primary()->pipeline.damage.total_damage,
                        ar->primary()->pipeline.damage.total_damage, 1e-12);
                }
            }

            ++passed;
        } catch (const std::exception& ex) {
            ++failed;
            std::cerr << "Soak iteration " << i << " exception: " << ex.what()
                      << "\n";
        } catch (...) {
            ++failed;
            std::cerr << "Soak iteration " << i << " unknown exception\n";
        }
        fs::remove_all(csvDir, ec);
    }

    auto t1 = std::chrono::steady_clock::now();
    double seconds =
        std::chrono::duration<double>(t1 - t0).count();

    std::cout << "\n[SoakTest] 1000 consecutive assessments:\n";
    std::cout << "  passed=" << passed << " failed=" << failed
              << " seconds=" << seconds << "\n";

    EXPECT_EQ(failed, 0) << "Some soak iterations failed";
    EXPECT_GE(passed, 990) << "Too few successful soak iterations";

    fs::remove_all(tmpDir, ec);
}

// ---------------------------------------------------------------------------
// Extended soak: run for at least targetSeconds (default 60s in test,
// 14400s = 4h in extended mode)
// ---------------------------------------------------------------------------
TEST(SoakTest, ExtendedSoak) {
    Rng rng(0x48534155ULL);
    fs::path tmpDir = fs::temp_directory_path() / "hsa_soak_extended_qa";
    std::error_code ec;
    fs::remove_all(tmpDir, ec);
    fs::create_directories(tmpDir);

    // Target: run for at least 60 seconds in CI (extended mode would be 4h)
    const double targetSeconds = 60.0;
    int passed = 0, failed = 0;
    auto t0 = std::chrono::steady_clock::now();
    int iteration = 0;

    while (true) {
        auto now = std::chrono::steady_clock::now();
        double elapsed =
            std::chrono::duration<double>(now - t0).count();
        if (elapsed >= targetSeconds) break;

        uint64_t seed = rng.eng();
        Rng sr(seed);
        try {
            int n = sr.uniformInt(10, 300);
            fs::path csvDir = tmpDir / ("ext_" + std::to_string(iteration));
            fs::create_directories(csvDir);
            std::ofstream o(csvDir / "data.csv");
            o << "time_s,s04,s09,s10,s14\n";
            double t = 0.0;
            double base = sr.uniform(-50, 50);
            double amp = sr.uniform(10, 200);
            double freq = sr.uniform(0.05, 2.0);
            for (int k = 0; k < n; ++k) {
                double hs = base + amp * std::sin(freq * k * 0.2);
                double b1 = sr.uniform(-10, 10);
                double b2 = sr.uniform(-2, 2);
                auto f = [&](double x) { return hs + b1 * x + b2 * x * x; };
                o << std::setprecision(10) << t << "," << f(0.4) << ","
                  << f(0.9) << "," << f(1.0) << "," << f(1.4) << "\n";
                t += 0.05;
            }
            o.close();

            json cfg;
            cfg["schema_version"] = "1.0";
            cfg["project"] = {{"name", "SoakExt"}, {"assessment_id", "soak"}};
            cfg["provenance"] = {
                {"data_origin", "synthetic"}, {"solver", "qa"},
                {"solver_version", "1.0"}, {"stress_recovery", "synthetic"},
                {"git_sha", "qa"}, {"source_description", "qa"}};
            cfg["geometry"] = {{"plate_thickness_mm", 30.0},
                               {"hot_spot_type", "a"},
                               {"joint_family", "welded_plate"}};
            cfg["material"] = {{"youngs_modulus_GPa", 210.0},
                               {"poisson_ratio", 0.3}};
            cfg["stress_history"] = {
                {"file", "data.csv"},
                {"time_column", "time_s"},
                {"time_unit", "s"},
                {"stress_unit", "MPa"},
                {"representation", "sampled"},
                {"columns",
                 {{"0.4", "s04"}, {"0.9", "s09"}, {"1.0", "s10"},
                  {"1.4", "s14"}}}};
            cfg["extrapolation"] = {
                {"method", "comparison"},
                {"reference_distances_ratio",
                 json::array({0.4, 0.9, 1.0, 1.4})},
                {"rainflow_convention", "thesis_four_point"}};
            cfg["s_n"] = {
                {"fatigue_class_mpa", 90.0},
                {"m1", 3.0},
                {"m2", 5.0},
                {"N_C", 2000000.0},
                {"N_knee", 10000000.0},
                {"N_cut", 100000000.0},
                {"convention", "VA"}};
            cfg["thickness_correction"] = {{"t_ref_mm", 25.0}, {"n_t", 0.2}};
            cfg["robustness"] = {{"enabled", false},
                                 {"samples_per_axis", 3},
                                 {"notes", "soak_ext"},
                                 {"intervals", json::array()}};

            fs::path cfgPath = csvDir / "assessment.json";
            std::ofstream ocfg(cfgPath);
            ocfg << cfg.dump(2);
            ocfg.close();

            auto loaded = loadConfigurationFile(cfgPath);
            EXPECT_TRUE(loaded.hasValue());

            auto table = loadCsvFile(loaded.value().datasetPath);
            EXPECT_TRUE(table.hasValue());

            auto ds = buildStressDataset(table.value(),
                                         loaded.value().config.stress_history,
                                         loaded.value().datasetPath.string());
            EXPECT_TRUE(ds.hasValue());

            AssessmentService svc;
            auto res = svc.run(loaded.value().config, ds.value(),
                               loaded.value().datasetPath.string(),
                               cfgPath.string(), "cfgsha", "datasha");
            EXPECT_TRUE(res.hasValue());

            if (res) {
                EXPECT_TRUE(std::isfinite(
                    res.value().primary()->pipeline.damage.total_damage));
                EXPECT_GE(res.value().primary()->pipeline.damage.total_damage,
                          0.0);
            }

            ++passed;
        } catch (const std::exception& ex) {
            ++failed;
            std::cerr << "Extended soak iteration " << iteration
                      << " exception: " << ex.what() << "\n";
        } catch (...) {
            ++failed;
            std::cerr << "Extended soak iteration " << iteration
                      << " unknown exception\n";
        }
        fs::remove_all(tmpDir / ("ext_" + std::to_string(iteration)), ec);
        ++iteration;
    }

    auto t1 = std::chrono::steady_clock::now();
    double seconds =
        std::chrono::duration<double>(t1 - t0).count();

    std::cout << "\n[SoakTest] Extended soak:\n";
    std::cout << "  iterations=" << iteration << " passed=" << passed
              << " failed=" << failed << " seconds=" << seconds << "\n";

    EXPECT_EQ(failed, 0) << "Some extended soak iterations failed";
    EXPECT_GE(iteration, 10) << "Too few extended soak iterations";

    fs::remove_all(tmpDir, ec);
}

} // namespace
