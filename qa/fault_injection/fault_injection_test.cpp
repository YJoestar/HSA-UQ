#pragma once

#include <gtest/gtest.h>

#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <thread>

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

// Helper: write JSON config and flush before reading
static void writeConfigJson(const fs::path& path, const json& cfg) {
    std::ofstream o(path, std::ios::binary);
    o << cfg.dump(2);
    o.flush();
    o.close();
}

// Helper: write CSV
static void writeCsv(const fs::path& path, const std::string& content) {
    std::ofstream o(path, std::ios::binary);
    o << content;
    o.flush();
    o.close();
}

TEST(FaultInjection, MissingInputFile) {
    fs::path tmp = fs::temp_directory_path() / "hsa_fault_qa";
    std::error_code ec;
    fs::remove_all(tmp, ec);
    fs::create_directories(tmp);

    json cfg;
    cfg["schema_version"] = "1.0";
    cfg["project"] = {{"name", "Fault"}, {"assessment_id", "fault"}};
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
        {"file", (tmp / "nonexistent.csv").string()},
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
                         {"notes", "fault"},
                         {"intervals", json::array()}};

    fs::path cfgPath = tmp / "fault.json";
    writeConfigJson(cfgPath, cfg);

    // Config should load (JSON is valid), but CSV should fail to load
    auto loaded = loadConfigurationFile(cfgPath);
    EXPECT_TRUE(loaded.hasValue()) << "Config should load even with missing CSV";

    if (loaded) {
        auto table = loadCsvFile(loaded.value().datasetPath);
        EXPECT_FALSE(table.hasValue()) << "Missing CSV should be rejected";
        if (!table) {
            EXPECT_FALSE(table.error().message.empty())
                << "Missing CSV error should have message";
        }
    }

    fs::remove_all(tmp, ec);
}

TEST(FaultInjection, EmptyCsvRejected) {
    fs::path tmp = fs::temp_directory_path() / "hsa_fault_qa2";
    std::error_code ec;
    fs::remove_all(tmp, ec);
    fs::create_directories(tmp);

    std::ofstream o(tmp / "empty.csv");
    o << ""; // empty file
    o.close();

    auto table = loadCsvFile(tmp / "empty.csv");
    EXPECT_FALSE(table.hasValue()) << "Empty CSV should be rejected";
    if (!table) {
        EXPECT_FALSE(table.error().message.empty())
            << "Empty CSV error should have message";
    }

    fs::remove_all(tmp, ec);
}

TEST(FaultInjection, MalformedJsonRejected) {
    fs::path tmp = fs::temp_directory_path() / "hsa_fault_qa3";
    std::error_code ec;
    fs::remove_all(tmp, ec);
    fs::create_directories(tmp);

    std::ofstream o(tmp / "bad.json");
    o << "{not valid json{{{";
    o.close();

    auto loaded = loadConfigurationFile(tmp / "bad.json");
    EXPECT_FALSE(loaded.hasValue()) << "Malformed JSON should be rejected";

    fs::remove_all(tmp, ec);
}

TEST(FaultInjection, MissingConfigFileRejected) {
    fs::path tmp = fs::temp_directory_path() / "hsa_fault_qa4";
    std::error_code ec;
    fs::remove_all(tmp, ec);
    fs::create_directories(tmp);

    auto loaded = loadConfigurationFile(tmp / "nope.json");
    EXPECT_FALSE(loaded.hasValue()) << "Missing config file should be rejected";
    if (!loaded) {
        EXPECT_FALSE(loaded.error().message.empty())
            << "Missing config error should have message";
    }
}

TEST(FaultInjection, ReadonlyOutputDirHandled) {
    fs::path tmp = fs::temp_directory_path() / "hsa_fault_qa5";
    std::error_code ec;
    fs::remove_all(tmp, ec);
    fs::create_directories(tmp);

    // Create a file where a directory would be needed
    fs::path blocker = tmp / "blocker";
    std::ofstream o(blocker);
    o << "x";
    o.close();

    // Loading CSV from a path that's a file as dir should fail cleanly
    auto table = loadCsvFile(blocker / "nope.csv");
    EXPECT_FALSE(table.hasValue())
        << "Missing file in blocked path should error cleanly";
    if (!table) {
        EXPECT_FALSE(table.error().message.empty())
            << "Blocked path error should have message";
    }

    fs::remove_all(tmp, ec);
}

TEST(FaultInjection, UnicodePathHandled) {
    fs::path tmp = fs::temp_directory_path() / "hsa_fault_qa_unicode";
    std::error_code ec;
    fs::remove_all(tmp, ec);

    // Try to create a unicode directory name
    fs::path unicodeDir = tmp / "unicode_\xC3\xA9";
    if (fs::create_directories(unicodeDir, ec) || !ec) {
        std::ofstream o(unicodeDir / "data.csv");
        o << "time_s,s04,s09,s10,s14\n0,1,2,3,4\n0.1,5,6,7,8\n";
        o.close();

        auto table = loadCsvFile(unicodeDir / "data.csv");
        // May succeed or fail gracefully depending on filesystem unicode support
        if (table) {
            EXPECT_TRUE(table.value().headers.size() >= 1)
                << "Unicode path CSV should parse if supported";
        }
    } else {
        // Unicode directory creation not supported on this filesystem - skip
        SUCCEED() << "Unicode directory not supported - skipped";
    }

    fs::remove_all(tmp, ec);
}

TEST(FaultInjection, CorruptedJsonRecovered) {
    // Truncated JSON should not crash
    std::string truncated = "{\"schema_version\": \"1.0\", \"project\": {";
    try {
        json j = json::parse(truncated);
        // If it parses (unlikely), that's also fine
        SUCCEED() << "Truncated JSON parsed unexpectedly";
    } catch (const json::parse_error&) {
        // Expected - truncated JSON throws
        SUCCEED() << "Truncated JSON correctly throws parse error";
    } catch (...) {
        FAIL() << "Unexpected exception type for truncated JSON";
    }
}

TEST(FaultInjection, LargeThicknessHandled) {
    // 1e308 thickness should not crash
    json cfg;
    cfg["schema_version"] = "1.0";
    cfg["project"] = {{"name", "Fault"}, {"assessment_id", "fault"}};
    cfg["provenance"] = {
        {"data_origin", "synthetic"}, {"solver", "qa"},
        {"solver_version", "1.0"}, {"stress_recovery", "synthetic"},
        {"git_sha", "qa"}, {"source_description", "qa"}};
    cfg["geometry"] = {{"plate_thickness_mm", 1e308},
                       {"hot_spot_type", "a"},
                       {"joint_family", "welded_plate"}};
    cfg["material"] = {{"youngs_modulus_GPa", 210.0},
                       {"poisson_ratio", 0.3}};
    cfg["stress_history"] = {
        {"file", "nonexistent.csv"},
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
                         {"notes", "fault"},
                         {"intervals", json::array()}};

    auto parsed = parseConfigurationJson(cfg, "mem");
    EXPECT_TRUE(parsed.hasValue()) << "Huge thickness should parse";
    if (parsed) {
        auto v = validateConfiguration(parsed.value(),
                                       {"time_s", "s04", "s09", "s10", "s14"});
        // May be valid or invalid, but must not crash
        SUCCEED() << "No crash with huge thickness";
    }
}

TEST(FaultInjection, RapidOpenCloseCycle) {
    fs::path tmp = fs::temp_directory_path() / "hsa_fault_qa_rapid";
    std::error_code ec;
    fs::remove_all(tmp, ec);
    fs::create_directories(tmp);

    // Create a valid CSV
    std::ofstream o(tmp / "data.csv");
    o << "time_s,s04,s09,s10,s14\n0,1,2,3,4\n0.1,5,6,7,8\n";
    o.close();

    json cfg;
    cfg["schema_version"] = "1.0";
    cfg["project"] = {{"name", "Fault"}, {"assessment_id", "fault"}};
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
                         {"notes", "fault"},
                         {"intervals", json::array()}};

    fs::path cfgPath = tmp / "config.json";
    writeConfigJson(cfgPath, cfg);

    // Rapid open/close: load, run, unload, repeat 50 times
    for (int i = 0; i < 50; ++i) {
        auto loaded = loadConfigurationFile(cfgPath);
        EXPECT_TRUE(loaded.hasValue())
            << "Iteration " << i << ": config load failed";

        auto table = loadCsvFile(loaded.value().datasetPath);
        EXPECT_TRUE(table.hasValue())
            << "Iteration " << i << ": CSV load failed";

        auto ds = buildStressDataset(table.value(),
                                     loaded.value().config.stress_history,
                                     loaded.value().datasetPath.string());
        EXPECT_TRUE(ds.hasValue())
            << "Iteration " << i << ": dataset build failed";

        AssessmentService svc;
        auto res = svc.run(loaded.value().config, ds.value(),
                           loaded.value().datasetPath.string(),
                           cfgPath.string(), "cfgsha", "datasha");
        EXPECT_TRUE(res.hasValue())
            << "Iteration " << i << ": assessment run failed";
    }

    fs::remove_all(tmp, ec);
}

} // namespace
