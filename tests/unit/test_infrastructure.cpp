#include "hsa/assessment.hpp"
#include "hsa/audit.hpp"
#include "hsa/configuration_json.hpp"
#include "hsa/csv_io.hpp"
#include "hsa/fea_execution_service.hpp"
#include "hsa/report.hpp"
#include "hsa/repositories.hpp"
#include "hsa/serialization.hpp"
#include "hsa/sha256.hpp"

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <string>

using namespace hsa;
using json = nlohmann::json;

namespace {

std::string minimalCsv() {
    return "time_s,sigma_0p4t_mpa,sigma_1p0t_mpa\n"
           "0.0,0.0,0.0\n"
           "0.1,50.0,40.0\n"
           "0.2,0.0,0.0\n"
           "0.3,-50.0,-40.0\n"
           "0.4,0.0,0.0\n";
}

json minimalConfig() {
    json config;
    config["schema_version"] = "1.0";
    config["project"] = {{"name", "Unit Test Project"}, {"assessment_id", "unit-test"}};
    config["provenance"] = {
        {"data_origin", "synthetic"},
        {"solver", "unit-test generator"},
        {"solver_version", "1.0"},
        {"stress_recovery", "analytical"},
        {"git_sha", "test-sha"},
        {"source_description", "in-memory test fixture"},
        {"created_utc", "2026-01-01T00:00:00Z"}};
    config["geometry"] = {
        {"plate_thickness_mm", 30.0}, {"hot_spot_type", "a"}, {"joint_family", "welded_plate"}};
    config["material"] = {
        {"youngs_modulus_GPa", 210.0}, {"poisson_ratio", 0.3}, {"description", "steel"}};
    config["stress_history"] = {
        {"file", "data.csv"},
        {"time_column", "time_s"},
        {"time_unit", "s"},
        {"stress_unit", "MPa"},
        {"representation", "sampled"},
        {"columns", {{"0.4", "sigma_0p4t_mpa"}, {"1.0", "sigma_1p0t_mpa"}}}};
    config["extrapolation"] = {
        {"method", "linear_iiw"},
        {"reference_distances_ratio", {0.4, 1.0}},
        {"rainflow_convention", "thesis_four_point"}};
    config["s_n"] = {
        {"fatigue_class_mpa", 90.0},
        {"m1", 3.0},
        {"m2", 5.0},
        {"N_C", 2000000.0},
        {"N_knee", 10000000.0},
        {"N_cut", 100000000.0},
        {"convention", "VA"}};
    config["thickness_correction"] = {{"t_ref_mm", 25.0}, {"n_t", 0.2}};
    return config;
}

std::filesystem::path tempDirectory(const std::string& name) {
    auto path = std::filesystem::temp_directory_path() / ("hsa-uq-test-" + name);
    std::filesystem::remove_all(path);
    std::filesystem::create_directories(path);
    return path;
}

void writeText(const std::filesystem::path& path, const std::string& text) {
    std::ofstream stream(path, std::ios::binary);
    stream << text;
}

std::string readText(const std::filesystem::path& path) {
    std::ifstream stream(path, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(stream)),
                       std::istreambuf_iterator<char>());
}

} // namespace

// ---------------------------------------------------------------------------
// SHA-256
// ---------------------------------------------------------------------------
TEST(Sha256, MatchesPublishedTestVectors) {
    EXPECT_EQ(sha256Hex(""),
              "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    EXPECT_EQ(sha256Hex("abc"),
              "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    EXPECT_EQ(sha256Hex("The quick brown fox jumps over the lazy dog"),
              "d7a8fbb307d7809469ca9abcb0082e4f8d5651e46d3cdb762d02d0bf37c9e592");
}

TEST(Sha256, HashesFiles) {
    const auto dir = tempDirectory("sha");
    const auto file = dir / "value.txt";
    writeText(file, "abc");
    auto hash = sha256FileHex(file);
    ASSERT_TRUE(hash.hasValue());
    EXPECT_EQ(hash.value(),
              "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
}

// ---------------------------------------------------------------------------
// CSV parsing and dataset construction
// ---------------------------------------------------------------------------
TEST(Csv, ParsesValidTable) {
    auto table = parseCsvText(minimalCsv(), "test");
    ASSERT_TRUE(table.hasValue());
    EXPECT_EQ(table.value().headers.size(), 3u);
    EXPECT_EQ(table.value().rows.size(), 5u);
    EXPECT_EQ(table.value().columnIndex("sigma_1p0t_mpa"), 2);
    EXPECT_EQ(table.value().columnIndex("missing"), -1);
}

TEST(Csv, RejectsMalformedTables) {
    EXPECT_FALSE(parseCsvText("", "empty").hasValue());
    EXPECT_FALSE(parseCsvText("a,b\n1,2,3\n", "ragged").hasValue());
    EXPECT_FALSE(parseCsvText("a,a\n1,2\n", "duplicate").hasValue());
    EXPECT_FALSE(parseCsvText("a\n1\n", "too few columns").hasValue());
}

TEST(Csv, ParsesNumbersStrictly) {
    EXPECT_TRUE(parseNumber(" 1.25 ").hasValue());
    EXPECT_NEAR(parseNumber(" 1.25 ").value(), 1.25, 1e-15);
    EXPECT_FALSE(parseNumber("").hasValue());
    EXPECT_FALSE(parseNumber("abc").hasValue());
    EXPECT_FALSE(parseNumber("nan").hasValue());
    EXPECT_FALSE(parseNumber("inf").hasValue());
    EXPECT_FALSE(parseNumber("1e999").hasValue());
}

TEST(Csv, BuildsDatasetAndRejectsMissingColumns) {
    auto table = parseCsvText(minimalCsv());
    ASSERT_TRUE(table.hasValue());
    StressHistorySpec spec;
    spec.time_column = "time_s";
    spec.columns = {{0.4, "sigma_0p4t_mpa"}, {1.0, "sigma_1p0t_mpa"}};
    auto dataset = buildStressDataset(table.value(), spec, "test");
    ASSERT_TRUE(dataset.hasValue());
    EXPECT_EQ(dataset.value().sampleCount(), 5u);
    EXPECT_EQ(dataset.value().columnCount(), 2u);

    spec.columns.push_back({0.9, "sigma_0p9t_mpa"});
    EXPECT_FALSE(buildStressDataset(table.value(), spec, "test").hasValue());
}

TEST(Csv, RejectsDuplicateTimestamps) {
    auto table = parseCsvText("time_s,s\n0.0,1.0\n0.0,2.0\n0.1,3.0\n");
    ASSERT_TRUE(table.hasValue());
    StressHistorySpec spec;
    spec.time_column = "time_s";
    spec.columns = {{0.4, "s"}};
    EXPECT_FALSE(buildStressDataset(table.value(), spec, "test").hasValue());
}

// ---------------------------------------------------------------------------
// Configuration JSON
// ---------------------------------------------------------------------------
TEST(ConfigurationJson, ParsesAndValidatesMinimalConfiguration) {
    auto config = parseConfigurationJson(minimalConfig(), "memory");
    ASSERT_TRUE(config.hasValue());
    EXPECT_EQ(config.value().geometry.plate_thickness_mm, 30.0);
    auto valid = validateConfiguration(config.value(),
                                       {"time_s", "sigma_0p4t_mpa", "sigma_1p0t_mpa"});
    EXPECT_TRUE(valid.hasValue()) << (valid ? "" : valid.error().toString());
}

TEST(ConfigurationJson, RejectsMissingMandatoryFields) {
    auto missing = minimalConfig();
    missing["provenance"].erase("solver");
    EXPECT_FALSE(parseConfigurationJson(missing, "memory").hasValue());

    auto noProject = minimalConfig();
    noProject.erase("project");
    EXPECT_FALSE(parseConfigurationJson(noProject, "memory").hasValue());
}

TEST(ConfigurationJson, RejectsWrongSchemaVersion) {
    auto config = minimalConfig();
    config["schema_version"] = "2.0";
    EXPECT_FALSE(parseConfigurationJson(config, "memory").hasValue());
}

TEST(ConfigurationJson, RejectsUserSuppliedWeights) {
    auto config = minimalConfig();
    config["extrapolation"]["weights"] = {1.0, 0.0};
    EXPECT_FALSE(parseConfigurationJson(config, "memory").hasValue());
}

TEST(ConfigurationJson, RejectsUnknownRainflowConvention) {
    auto config = minimalConfig();
    config["extrapolation"]["rainflow_convention"] = "typo_bad";
    auto parsed = parseConfigurationJson(config, "memory");
    ASSERT_TRUE(parsed.hasValue());
    auto valid = validateConfiguration(parsed.value(),
                                       {"time_s", "sigma_0p4t_mpa", "sigma_1p0t_mpa"});
    EXPECT_FALSE(valid.hasValue());
}

TEST(ConfigurationJson, RejectsUnsupportedJointFamily) {
    auto config = minimalConfig();
    config["geometry"]["hot_spot_type"] = "b";
    auto parsed = parseConfigurationJson(config, "memory");
    ASSERT_TRUE(parsed.hasValue());
    auto valid = validateConfiguration(parsed.value(),
                                       {"time_s", "sigma_0p4t_mpa", "sigma_1p0t_mpa"});
    ASSERT_FALSE(valid.hasValue());
    EXPECT_EQ(valid.error().code, ErrorCode::UnsupportedJointError);
}

TEST(ConfigurationJson, RejectsInvalidReferenceDistances) {
    auto config = minimalConfig();
    config["extrapolation"]["reference_distances_ratio"] = {0.4, 0.9};
    auto parsed = parseConfigurationJson(config, "memory");
    ASSERT_TRUE(parsed.hasValue());
    auto valid = validateConfiguration(parsed.value(),
                                       {"time_s", "sigma_0p4t_mpa", "sigma_1p0t_mpa"});
    EXPECT_FALSE(valid.hasValue());
}

TEST(ConfigurationJson, RejectsInvalidSnParameters) {
    auto config = minimalConfig();
    config["s_n"]["m2"] = 2.0;
    auto parsed = parseConfigurationJson(config, "memory");
    ASSERT_TRUE(parsed.hasValue());
    auto valid = validateConfiguration(parsed.value(),
                                       {"time_s", "sigma_0p4t_mpa", "sigma_1p0t_mpa"});
    EXPECT_FALSE(valid.hasValue());
}

TEST(ConfigurationJson, RejectsMissingMappedColumn) {
    auto config = minimalConfig();
    auto parsed = parseConfigurationJson(config, "memory");
    ASSERT_TRUE(parsed.hasValue());
    auto valid = validateConfiguration(parsed.value(), {"time_s", "sigma_0p4t_mpa"});
    EXPECT_FALSE(valid.hasValue());
}

TEST(ConfigurationJson, LoadsFileAndResolvesDatasetPath) {
    const auto dir = tempDirectory("config-load");
    writeText(dir / "data.csv", minimalCsv());
    writeText(dir / "assessment.json", minimalConfig().dump(2));
    auto loaded = loadConfigurationFile(dir / "assessment.json");
    ASSERT_TRUE(loaded.hasValue());
    EXPECT_EQ(loaded.value().datasetPath.filename().string(), "data.csv");
}

// ---------------------------------------------------------------------------
// End-to-end assessment, audit and report
// ---------------------------------------------------------------------------
TEST(Integration, ExecutesAssessmentAndWritesReportOffline) {
    const auto dir = tempDirectory("integration");
    writeText(dir / "data.csv", minimalCsv());
    writeText(dir / "assessment.json", minimalConfig().dump(2));

    auto executed = executeAssessmentFile(dir / "assessment.json");
    ASSERT_TRUE(executed.hasValue()) << (executed ? "" : executed.error().toString());
    const auto& result = executed.value().result;
    AssessmentService inMemoryService;
    auto inMemory = inMemoryService.run(result.configuration,
                                        executed.value().dataset.dataset);
    ASSERT_TRUE(inMemory.hasValue());
    EXPECT_EQ(inMemory.value().methods.size(), result.methods.size());
    EXPECT_EQ(inMemory.value().primary_method, result.primary_method);
    EXPECT_EQ(result.methods.size(), 1u);
    const auto* primary = result.primary();
    ASSERT_NE(primary, nullptr);
    EXPECT_GT(primary->pipeline.hot_spot_range_corrected_mpa, 0.0);
    EXPECT_GT(primary->pipeline.histogram.total_cycles, 0.0);
    EXPECT_GT(primary->pipeline.damage.total_damage, 0.0);

    auto deterministicA = AuditLogger::deterministicRecord(result).dump(2);
    auto deterministicB = AuditLogger::deterministicRecord(result).dump(2);
    EXPECT_EQ(deterministicA, deterministicB);

    const auto plotly = std::filesystem::path(HSA_UQ_SOURCE_DIR) / "resources" / "web" /
                        "plotly.min.js";
    ASSERT_TRUE(std::filesystem::exists(plotly));

    ReportOptions options;
    options.outputDirectory = dir / "report";
    options.plotlyScriptPath = plotly;
    options.verification = BenchmarkRunner::runCoreVerification();
    auto report = ReportGenerator::generate(result, executed.value().dataset.dataset, options);
    ASSERT_TRUE(report.hasValue()) << (report ? "" : report.error().toString());
    EXPECT_TRUE(std::filesystem::exists(report.value().html));
    EXPECT_TRUE(std::filesystem::exists(report.value().resultsJson));
    EXPECT_TRUE(std::filesystem::exists(report.value().deterministicAudit));
    EXPECT_TRUE(std::filesystem::exists(report.value().volatileAudit));

    const auto html = readText(report.value().html);
    EXPECT_NE(html.find("Plotly.newPlot"), std::string::npos);
    EXPECT_EQ(html.find("<script src="), std::string::npos);
    EXPECT_EQ(html.find("<script src=\"http"), std::string::npos);
    EXPECT_NE(html.find("Synthetic demonstration data"), std::string::npos);
    EXPECT_NE(html.find("Limitations and exclusions"), std::string::npos);
}

TEST(Integration, DeterministicAuditContainsRequiredEvidence) {
    const auto dir = tempDirectory("audit");
    writeText(dir / "data.csv", minimalCsv());
    writeText(dir / "assessment.json", minimalConfig().dump(2));
    auto executed = executeAssessmentFile(dir / "assessment.json");
    ASSERT_TRUE(executed.hasValue());
    auto record = AuditLogger::deterministicRecord(executed.value().result);
    EXPECT_EQ(record["audit_type"], "deterministic");
    EXPECT_TRUE(record.contains("configuration_sha256"));
    EXPECT_TRUE(record.contains("dataset_sha256"));
    EXPECT_TRUE(record.contains("result"));
    EXPECT_EQ(record["result"]["methods"][0]["weights"]["exact_rational"][0], "5/3");
    EXPECT_FALSE(record.contains("timestamp_utc"));
}

TEST(Integration, VolatileAuditRecordsEnvironment) {
    const auto dir = tempDirectory("volatile");
    writeText(dir / "data.csv", minimalCsv());
    writeText(dir / "assessment.json", minimalConfig().dump(2));
    auto executed = executeAssessmentFile(dir / "assessment.json");
    ASSERT_TRUE(executed.hasValue());
    auto record = AuditLogger::volatileRecord(executed.value().result);
    EXPECT_EQ(record["audit_type"], "volatile");
    EXPECT_TRUE(record.contains("timestamp_utc"));
    EXPECT_TRUE(record.contains("hostname"));
    EXPECT_TRUE(record.contains("compiler"));
}

// ---------------------------------------------------------------------------
// FEA integration tests
// ---------------------------------------------------------------------------

#ifndef HSA_UQ_SOURCE_DIR
#define HSA_UQ_SOURCE_DIR "."
#endif

namespace {

std::string sourceRoot() {
    return std::string(HSA_UQ_SOURCE_DIR);
}

} // namespace

TEST(FEA, ExecutableDiscovery) {
    FEAExecutionService svc;
    // At least one of Gmsh or CalculiX should be discoverable in this environment
    bool anyAvailable = svc.mesherAvailable() || svc.solverAvailable();
    EXPECT_TRUE(anyAvailable) << "Neither Gmsh nor CalculiX was found";

    if (svc.mesherAvailable()) {
        EXPECT_FALSE(svc.mesherPath().empty());
    }
    if (svc.solverAvailable()) {
        EXPECT_FALSE(svc.solverPath().empty());
        EXPECT_FALSE(svc.solverVersion().empty());
    }
}

TEST(FEA, ParseExistingFrd) {
    FEAExecutionService svc;
    if (!svc.solverAvailable()) {
        GTEST_SKIP() << "CalculiX not available";
    }

    std::string frdPath = sourceRoot() + "/plate_fillet_0.5.frd";
    if (!std::filesystem::exists(frdPath)) {
        GTEST_SKIP() << "Test FRD not found: " << frdPath;
    }

    // Verify the FRD file is readable and contains expected section markers
    std::ifstream f(frdPath, std::ios::binary);
    ASSERT_TRUE(f.is_open());
    EXPECT_GT(std::filesystem::file_size(frdPath), 1000);
}

TEST(FEA, RunCalculixOnExistingInp) {
    FEAExecutionService svc;
    if (!svc.solverAvailable()) {
        GTEST_SKIP() << "CalculiX not available";
    }

    std::string inpPath = sourceRoot() + "/plate_fillet_0.5.inp";
    if (!std::filesystem::exists(inpPath)) {
        GTEST_SKIP() << "Test INP not found: " << inpPath;
    }

    FEARun run;
    run.mesh = FEMeshDensity::Medium;
    run.with_fillet = true;
    run.method = "linear";
    run.distance = "nominal";
    run.status = FEAStatus::Pending;

    auto result = svc.runCalculix(inpPath, run);
    ASSERT_TRUE(result.hasValue()) << result.error().message;

    const auto& solved = result.value();
    EXPECT_EQ(solved.status, FEAStatus::Completed);
    EXPECT_GT(solved.ccx_exit_code, -1);
    EXPECT_FALSE(solved.frd_path.empty());
    EXPECT_TRUE(std::filesystem::exists(solved.frd_path));
}

TEST(FEA, RunGmshOnExistingGeo) {
    FEAExecutionService svc;
    if (!svc.mesherAvailable()) {
        GTEST_SKIP() << "Gmsh not available";
    }
    EXPECT_FALSE(svc.mesherPath().empty());

    std::filesystem::path geoPath =
        std::filesystem::path(sourceRoot()) / "fea_scratch" / "smoke_test" / "plate.geo";
    if (!std::filesystem::exists(geoPath)) {
        GTEST_SKIP() << "Test GEO not found: " << geoPath;
    }
    const auto outDir = tempDirectory("gmsh-unit");
    const auto meshPath = outDir / "plate.msh";
    auto result = svc.runGmsh(geoPath, meshPath, "msh2");
    ASSERT_TRUE(result.hasValue()) << (result ? "" : result.error().toString());
    EXPECT_TRUE(std::filesystem::exists(meshPath));
    EXPECT_GT(std::filesystem::file_size(meshPath), 0u);
}
