#include "hsa/demo.hpp"
#include "hsa/rainflow.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace {

using namespace hsa;

std::filesystem::path testRoot() {
    const auto root = std::filesystem::path(HSA_UQ_TEST_OUTPUT_DIR) / "classroom-demo";
    std::filesystem::create_directories(root);
    return root;
}

std::string readFile(const std::filesystem::path& path) {
    std::ifstream stream(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(stream),
                       std::istreambuf_iterator<char>());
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

TEST(ClassroomDemo, DatasetMatchesAnalyticalField) {
    std::string csv;
    const auto dataset = ClassroomDemoRunner::buildDataset(&csv);
    ASSERT_TRUE(dataset.hasValue()) << dataset.error().toString();
    const auto& value = dataset.value();
    EXPECT_EQ(value.sampleCount(), 2481u);
    EXPECT_EQ(value.columnCount(), 4u);
    ASSERT_GE(value.time().size(), 31u);
    ASSERT_GE(value.columns().front().values_mpa.size(), 31u);

    EXPECT_NE(csv.find(
                  "time_s,sigma_0p4t_mpa,sigma_0p9t_mpa,sigma_1p0t_mpa,sigma_1p4t_mpa"),
              std::string::npos);
    EXPECT_NEAR(value.time()[30], 0.6, 1e-12);

    // At the first block peak a = 45 MPa and the surface stresses follow
    // sigma = a + 0.15a*xi + 0.25a*xi^2 exactly.
    const double ratios[4] = {0.4, 0.9, 1.0, 1.4};
    for (std::size_t i = 0; i < 4; ++i) {
        const double xi = ratios[i];
        const double expected = 45.0 + 0.15 * 45.0 * xi + 0.25 * 45.0 * xi * xi;
        EXPECT_NEAR(value.columns()[i].values_mpa[30], expected, 1e-9);
        EXPECT_NEAR(value.columns()[i].ratio_to_thickness, xi, 1e-12);
    }
}

TEST(ClassroomDemo, AppendixARainflowExample) {
    RainflowCounter counter(RainflowConvention::ThesisFourPoint);
    const std::vector<double> reversals{0.0, 5.0, -3.0, 4.0, -3.0, 6.0, 0.0};
    const auto histogram = counter.countReversals(reversals);
    ASSERT_TRUE(histogram.hasValue()) << histogram.error().toString();
    const auto& value = histogram.value();
    EXPECT_EQ(value.full_cycle_count, 1u);
    EXPECT_EQ(value.half_cycle_count, 4u);
    EXPECT_TRUE(hasBin(value, 7.0, 0.5, 1.0));
    EXPECT_TRUE(hasBin(value, 5.0, 2.5, 0.5));
    EXPECT_TRUE(hasBin(value, 8.0, 1.0, 0.5));
    EXPECT_TRUE(hasBin(value, 9.0, 1.5, 0.5));
    EXPECT_TRUE(hasBin(value, 6.0, 3.0, 0.5));
}

TEST(ClassroomDemo, FullRunProducesValidatedArtifacts) {
    const auto root = testRoot() / "full-run";
    std::filesystem::remove_all(root);

    DemoOptions options;
    options.workspaceRoot = root;
    options.plotlyScriptPath =
        std::filesystem::path(HSA_UQ_SOURCE_DIR) / "resources" / "web" / "plotly.min.js";
    options.writeReport = true;
    options.runDeterminismCheck = true;

    const auto run = ClassroomDemoRunner::run(options);
    ASSERT_TRUE(run.hasValue()) << run.error().toString();
    const auto& demo = run.value();

    EXPECT_EQ(demo.scenarios.size(), 4u);
    EXPECT_TRUE(demo.validation.allPassed())
        << demo.validation.failed << " validation checks failed";
    EXPECT_TRUE(std::filesystem::exists(demo.datasetPath));
    EXPECT_TRUE(std::filesystem::exists(demo.manifestPath));
    EXPECT_TRUE(std::filesystem::exists(demo.validationPath));
    ASSERT_TRUE(std::filesystem::exists(demo.reportPath));
    EXPECT_FALSE(demo.datasetSha256.empty());
    EXPECT_FALSE(demo.reportSha256.empty());

    const auto* linearVA = demo.linearVA();
    const auto* quadraticVA = demo.quadraticVA();
    const auto* linearCA = demo.linearCA();
    const auto* quadraticCA = demo.quadraticCA();
    ASSERT_NE(linearVA, nullptr);
    ASSERT_NE(quadraticVA, nullptr);
    ASSERT_NE(linearCA, nullptr);
    ASSERT_NE(quadraticCA, nullptr);
    ASSERT_NE(linearVA->result.primary(), nullptr);
    ASSERT_NE(quadraticVA->result.primary(), nullptr);

    EXPECT_NEAR(linearVA->result.primary()->pipeline.hot_spot_range_uncorrected_mpa, 81.0,
                1e-6);
    EXPECT_NEAR(quadraticVA->result.primary()->pipeline.hot_spot_range_uncorrected_mpa, 90.0,
                1e-6);
    const double factor = std::pow(25.0 / 30.0, 0.2);
    EXPECT_NEAR(linearVA->result.primary()->pipeline.thickness_factor, factor, 1e-12);
    EXPECT_NEAR(quadraticVA->result.primary()->pipeline.thickness_factor, factor, 1e-12);
    EXPECT_LE(linearCA->result.primary()->pipeline.damage.total_damage,
              linearVA->result.primary()->pipeline.damage.total_damage);
    EXPECT_LE(quadraticCA->result.primary()->pipeline.damage.total_damage,
              quadraticVA->result.primary()->pipeline.damage.total_damage);

    const auto& histogram = linearVA->result.primary()->pipeline.histogram;
    EXPECT_GT(histogram.total_cycles, 0.0);
    double below = 0.0;
    double middle = 0.0;
    double above = 0.0;
    for (const auto& bin : histogram.bins) {
        if (bin.range_mpa < linearVA->cutOffStressMpa) {
            below += bin.cycles;
        } else if (bin.range_mpa < linearVA->kneeStressMpa) {
            middle += bin.cycles;
        } else {
            above += bin.cycles;
        }
    }
    EXPECT_GT(below, 0.0);
    EXPECT_GT(middle, 0.0);
    EXPECT_GT(above, 0.0);

    const std::string report = readFile(demo.reportPath);
    EXPECT_NE(report.find("SYNTHETIC ANALYTICAL DEMONSTRATION"), std::string::npos);
    EXPECT_NE(report.find("FEA MESH STUDY - EXTERNAL SOLVER DATA REQUIRED"),
              std::string::npos);
    EXPECT_NE(report.find("Plotly.newPlot"), std::string::npos);
    EXPECT_NE(report.find("chart-demo-rainflow"), std::string::npos);
    EXPECT_NE(report.find(demo.datasetSha256), std::string::npos);
}

TEST(ClassroomDemo, TwentyRepeatRunsAreDeterministicAndIsolated) {
    const auto root = testRoot() / "repeat-runs";
    std::filesystem::remove_all(root);

    std::string referenceDatasetHash;
    double referenceRange = 0.0;
    double referenceDamage = 0.0;

    for (int runIndex = 0; runIndex < 20; ++runIndex) {
        DemoOptions options;
        options.workspaceRoot = root;
        options.writeReport = false;
        options.runDeterminismCheck = false;

        const auto run = ClassroomDemoRunner::run(options);
        ASSERT_TRUE(run.hasValue()) << "run " << runIndex << ": " << run.error().toString();
        const auto& demo = run.value();
        ASSERT_TRUE(demo.validation.allPassed())
            << "run " << runIndex << " failed a validation check";
        const auto* linearVA = demo.linearVA();
        ASSERT_NE(linearVA, nullptr);
        ASSERT_NE(linearVA->result.primary(), nullptr);

        if (runIndex == 0) {
            referenceDatasetHash = demo.datasetSha256;
            referenceRange = linearVA->result.primary()->pipeline.hot_spot_range_corrected_mpa;
            referenceDamage = linearVA->result.primary()->pipeline.damage.total_damage;
        } else {
            EXPECT_EQ(demo.datasetSha256, referenceDatasetHash) << "run " << runIndex;
            EXPECT_DOUBLE_EQ(
                linearVA->result.primary()->pipeline.hot_spot_range_corrected_mpa,
                referenceRange) << "run " << runIndex;
            EXPECT_DOUBLE_EQ(
                linearVA->result.primary()->pipeline.damage.total_damage,
                referenceDamage) << "run " << runIndex;
        }

        // Only the known demonstration subdirectories are recreated.
        EXPECT_TRUE(std::filesystem::exists(root / "source" / ClassroomDemoRunner::kDatasetFileName));
        EXPECT_TRUE(std::filesystem::exists(root / "runs" / "run_001" / "results.json"));
        EXPECT_TRUE(std::filesystem::exists(root / "runs" / "run_004" / "results.json"));
        EXPECT_TRUE(std::filesystem::exists(root / "audit" / "demo_manifest.json"));
        EXPECT_FALSE(std::filesystem::exists(root / "reports" / "unexpected.txt"));
    }
}
