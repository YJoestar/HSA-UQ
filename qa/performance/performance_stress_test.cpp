
#include <gtest/gtest.h>

#include <chrono>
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
#include "hsa/sn_curve.hpp"
#include "hsa/stress_history.hpp"
#include "hsa/thickness.hpp"
#include "hsa/verification.hpp"

#include <nlohmann/json.hpp>

using namespace hsa;
using json = nlohmann::json;
namespace fs = std::filesystem;

namespace {

struct PerfResult {
    std::string stage;
    int64_t samples;
    double seconds;
    double peakMb;
};

// ---------------------------------------------------------------------------
// Deterministic RNG
// ---------------------------------------------------------------------------
struct Rng {
    explicit Rng(uint64_t seed) : eng(seed) {}
    std::mt19937_64 eng;
    double uniform(double lo, double hi) {
        std::uniform_real_distribution<double> d(lo, hi);
        return d(eng);
    }
};

// ---------------------------------------------------------------------------
// Build a CSV of nSamples
// ---------------------------------------------------------------------------
static fs::path buildCsv(int nSamples, const fs::path& dir, Rng& rng) {
    fs::create_directories(dir);
    fs::path p = dir / ("perf_" + std::to_string(nSamples) + ".csv");
    std::ofstream o(p);
    o << "time_s,s04,s09,s10,s14\n";
    double t = 0.0;
    double base = rng.uniform(-50, 50);
    double amp = rng.uniform(10, 200);
    double freq = rng.uniform(0.05, 2.0);
    for (int i = 0; i < nSamples; ++i) {
        double hs = base + amp * std::sin(freq * i * 0.2);
        double b1 = rng.uniform(-10, 10);
        double b2 = rng.uniform(-2, 2);
        auto f = [&](double x) { return hs + b1 * x + b2 * x * x; };
        o << std::setprecision(10) << t << "," << f(0.4) << "," << f(0.9) << ","
          << f(1.0) << "," << f(1.4) << "\n";
        t += 0.05;
    }
    return p;
}

// ---------------------------------------------------------------------------
// Run one size through the full pipeline and time each stage
// ---------------------------------------------------------------------------
static PerfResult runPipelineTimed(const std::string& stage, int nSamples,
                                   const fs::path& csvPath) {
    PerfResult r;
    r.stage = stage;
    r.samples = nSamples;

    auto t0 = std::chrono::high_resolution_clock::now();

    // Build JSON config inline
    json cfg;
    cfg["schema_version"] = "1.0";
    cfg["project"] = {{"name", "Perf"}, {"assessment_id", "perf"}};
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
        {"file", csvPath.string()},
        {"time_column", "time_s"},
        {"time_unit", "s"},
        {"stress_unit", "MPa"},
        {"representation", "sampled"},
        {"columns",
         {{"0.4", "s04"}, {"0.9", "s09"}, {"1.0", "s10"}, {"1.4", "s14"}}}};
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
                         {"notes", "perf"},
                         {"intervals", json::array()}};

    fs::path cfgPath = csvPath;
    cfgPath.replace_extension(".json");
    std::ofstream ocfg(cfgPath);
    ocfg << cfg.dump(2);
    ocfg.close();

    auto loaded = loadConfigurationFile(cfgPath);
    EXPECT_TRUE(loaded.hasValue()) << "Config load failed";

    auto table = loadCsvFile(loaded.value().datasetPath);
    EXPECT_TRUE(table.hasValue()) << "CSV load failed";

    auto ds = buildStressDataset(table.value(),
                                 loaded.value().config.stress_history,
                                 loaded.value().datasetPath.string());
    EXPECT_TRUE(ds.hasValue()) << "Dataset build failed";

    AssessmentService svc;
    auto res = svc.run(loaded.value().config, ds.value(),
                       loaded.value().datasetPath.string(), cfgPath.string(),
                       "cfgsha", "datasha");
    EXPECT_TRUE(res.hasValue()) << "Assessment run failed";

    auto t1 = std::chrono::high_resolution_clock::now();
    r.seconds = std::chrono::duration<double>(t1 - t0).count();

    // Rough memory estimate (process RSS not easily available cross-platform;
    // use dataset size as proxy)
    r.peakMb = (double)nSamples * 4.0 * 5.0 / (1024.0 * 1024.0); // ~5 doubles
    return r;
}

// ---------------------------------------------------------------------------
// TEST: Performance stress across dataset sizes
// ---------------------------------------------------------------------------
TEST(PerformanceStress, PipelineAcrossSizes) {
    Rng rng(0x48534155ULL);
    fs::path tmpDir = fs::temp_directory_path() / "hsa_perf_qa";
    std::error_code ec;
    fs::remove_all(tmpDir, ec);
    fs::create_directories(tmpDir);

    std::vector<int> sizes = {100, 1000, 10000, 100000, 1000000};
    std::vector<PerfResult> results;

    std::cout << "\n[PerformanceStress] Pipeline timing across dataset sizes:\n";
    std::cout << "  samples\ttotal_seconds\tsamples_per_sec\tpeakMb_est\n";

    for (int n : sizes) {
        fs::path csvPath = buildCsv(n, tmpDir, rng);
        PerfResult r = runPipelineTimed("full_pipeline", n, csvPath);
        results.push_back(r);
        double sps = r.seconds > 0 ? (double)n / r.seconds : 0.0;
        std::cout << "  " << n << "\t" << r.seconds << "\t" << sps << "\t"
                  << r.peakMb << "\n";
    }

    // Verify thesis target: 1M samples < 5 seconds
    auto it = std::find_if(results.begin(), results.end(),
                           [](const PerfResult& r) { return r.samples == 1000000; });
    if (it != results.end()) {
        std::cout << "\n[PerformanceStress] 1M samples: " << it->seconds
                  << " seconds (thesis target: < 5.0 s)\n";
        EXPECT_LT(it->seconds, 5.0)
            << "1M-sample assessment exceeded 5 second thesis target";
    }

    // Verify monotonic-ish scaling (larger shouldn't be disproportionately
    // slower per sample)
    for (size_t i = 1; i < results.size(); ++i) {
        double prevSps = (double)results[i - 1].samples /
                         results[i - 1].seconds;
        double currSps = (double)results[i].samples / results[i].seconds;
        std::cout << "  scaling " << results[i - 1].samples << "->"
                  << results[i].samples << ": " << prevSps << "->" << currSps
                  << " samples/sec\n";
        // Allow up to 5x slowdown per sample (algorithm should be O(n))
        EXPECT_GT(currSps, prevSps / 5.0)
            << "Performance degradation too severe between "
            << results[i - 1].samples << " and " << results[i].samples;
    }

    fs::remove_all(tmpDir, ec);
}

} // namespace
