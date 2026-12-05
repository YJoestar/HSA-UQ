#pragma once

#include "hsa/assessment.hpp"
#include "hsa/stress_history.hpp"
#include "hsa/verification.hpp"

#include <atomic>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace hsa {

// The classroom demonstration is deliberately a first-class, reproducible
// scenario rather than a GUI-only script. It generates a deterministic
// analytical stress field, pushes it through the real assessment engine four
// times (linear/quadratic x CA/VA) and validates the plotted results against
// closed-form expectations. No finite-element or experimental claim is made.

enum class DemoScenario {
    LinearVA = 0,
    QuadraticVA = 1,
    LinearCA = 2,
    QuadraticCA = 3,
};

[[nodiscard]] const char* demoScenarioId(DemoScenario scenario);
[[nodiscard]] const char* demoScenarioTitle(DemoScenario scenario);
[[nodiscard]] const char* demoScenarioMethod(DemoScenario scenario);
[[nodiscard]] FatigueConvention demoScenarioConvention(DemoScenario scenario);

struct DemoProgress {
    int completed{0};
    int total{0};
    std::string stage;
    std::string message;
};

using DemoProgressCallback = std::function<void(const DemoProgress&)>;

struct DemoScenarioResult {
    DemoScenario scenario{DemoScenario::LinearVA};
    std::string id;
    std::string title;
    AssessmentConfiguration configuration;
    AssessmentResult result;
    std::filesystem::path runDirectory;
    std::filesystem::path configurationPath;
    std::filesystem::path resultsPath;
    std::filesystem::path deterministicAuditPath;
    std::filesystem::path volatileAuditPath;
    std::string configurationSha256;
    std::string deterministicAuditSha256;
    std::string resultsSha256;
    double kneeStressMpa{0.0};
    double cutOffStressMpa{0.0};
};

struct DemoValidationCheck {
    std::string id;
    std::string description;
    bool passed{false};
    std::string expected;
    std::string actual;
    std::string notes;
};

struct DemoValidation {
    std::vector<DemoValidationCheck> checks;
    int passed{0};
    int failed{0};

    [[nodiscard]] bool allPassed() const { return failed == 0 && !checks.empty(); }
};

struct DemoResult {
    std::filesystem::path workspaceRoot;
    std::filesystem::path sourceDirectory;
    std::filesystem::path datasetPath;
    std::filesystem::path runsDirectory;
    std::filesystem::path reportsDirectory;
    std::filesystem::path auditDirectory;
    std::string datasetSha256;
    StressDataset dataset;
    std::vector<DemoScenarioResult> scenarios;
    DemoValidation validation;
    std::filesystem::path reportPath;
    std::string reportSha256;
    std::filesystem::path manifestPath;
    std::filesystem::path validationPath;
    std::string manifestSha256;
    std::string generatedUtc;
    std::string softwareVersion;
    std::string compiler;
    std::string buildType;
    std::vector<std::string> warnings;

    [[nodiscard]] const DemoScenarioResult* scenario(DemoScenario value) const;
    [[nodiscard]] const DemoScenarioResult* scenario(const std::string& id) const;
    [[nodiscard]] const DemoScenarioResult* linearVA() const {
        return scenario(DemoScenario::LinearVA);
    }
    [[nodiscard]] const DemoScenarioResult* quadraticVA() const {
        return scenario(DemoScenario::QuadraticVA);
    }
    [[nodiscard]] const DemoScenarioResult* linearCA() const {
        return scenario(DemoScenario::LinearCA);
    }
    [[nodiscard]] const DemoScenarioResult* quadraticCA() const {
        return scenario(DemoScenario::QuadraticCA);
    }
    [[nodiscard]] double cutOffStressMpa() const;
    [[nodiscard]] double kneeStressMpa() const;
};

struct DemoOptions {
    std::filesystem::path workspaceRoot;
    std::filesystem::path plotlyScriptPath;
    bool writeReport{true};
    bool runDeterminismCheck{true};
    DemoProgressCallback progress;
    const std::atomic_bool* cancelFlag{nullptr};
};

class ClassroomDemoRunner {
public:
    [[nodiscard]] static Result<DemoResult> run(const DemoOptions& options);

    // Deterministic analytical field generator. Exposed for tests and for the
    // reference dataset generator in examples/classroom_demo.
    [[nodiscard]] static Result<StressDataset> buildDataset(std::string* csvOut = nullptr);

    // Re-runs the mathematical checks against an existing result set.
    [[nodiscard]] static Result<DemoValidation> validate(const DemoResult& demo);

    static constexpr const char* kDatasetFileName = "classroom_demo_stress_history.csv";
    static constexpr const char* kReportFileName =
        "HSA-UQ_Classroom_Demonstration_Report.html";
};

[[nodiscard]] Result<std::filesystem::path> generateClassroomDemoReport(
    const DemoResult& demo, const std::filesystem::path& plotlyScriptPath,
    const std::filesystem::path& outputPath);

} // namespace hsa
