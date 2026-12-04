#include "hsa/report.hpp"
#include "hsa/repositories.hpp"
#include "hsa/verification.hpp"
#include "hsa/version.hpp"

#include <CLI/CLI.hpp>

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

namespace {

std::filesystem::path executablePath(const char* argv0) {
    std::error_code ec;
    auto path = std::filesystem::absolute(argv0, ec);
    if (ec) return {};
    return path.lexically_normal();
}

std::filesystem::path findPlotly(const std::filesystem::path& overridePath,
                                 const std::filesystem::path& exePath) {
    if (!overridePath.empty()) return overridePath;
    if (const char* env = std::getenv("HSA_UQ_PLOTLY")) {
        if (*env != '\0') return std::filesystem::path(env);
    }
    std::vector<std::filesystem::path> candidates;
    if (!exePath.empty()) {
        const auto dir = exePath.parent_path();
        candidates.push_back(dir / "resources" / "web" / "plotly.min.js");
        candidates.push_back(dir / ".." / "resources" / "web" / "plotly.min.js");
        candidates.push_back(dir / ".." / "share" / "hsa-uq" / "resources" / "web" /
                             "plotly.min.js");
    }
    candidates.push_back(std::filesystem::current_path() / "resources" / "web" / "plotly.min.js");
    for (const auto& candidate : candidates) {
        std::error_code ec;
        if (std::filesystem::exists(candidate, ec)) return candidate.lexically_normal();
    }
    return {};
}

void printError(const hsa::Error& error) {
    std::cerr << "error [" << error.codeName() << "] " << error.message;
    if (!error.context.empty()) std::cerr << " (" << error.context << ")";
    std::cerr << '\n';
}

void printReportSummary(const hsa::AssessmentResult& result) {
    const auto* primary = result.primary();
    if (primary == nullptr) return;
    std::cout << "Assessment: " << result.assessment_id << "\n";
    std::cout << "  Dataset: " << result.dataset_path << "\n";
    std::cout << "  Samples: " << result.sample_count << "\n";
    std::cout << "  Primary method: " << primary->method << "\n";
    std::cout << "  Hot-spot range (uncorrected): "
              << primary->pipeline.hot_spot_range_uncorrected_mpa << " MPa\n";
    std::cout << "  Hot-spot range (corrected):   "
              << primary->pipeline.hot_spot_range_corrected_mpa << " MPa\n";
    std::cout << "  Rainflow cycles: " << primary->pipeline.histogram.total_cycles << "\n";
    std::cout << "  Miner damage D: " << primary->pipeline.damage.total_damage << "\n";
    std::cout << "  Critical (D >= 1): "
              << (primary->pipeline.damage.critical ? "yes" : "no") << "\n";
}

} // namespace

int main(int argc, char** argv) {
    CLI::App app{"HSA-UQ - Hot-Spot Analysis with Uncertainty Quantification"};
    app.set_version_flag("--version", hsa::kApplicationVersion);
    const auto exePath = executablePath(argv[0]);

    std::string configPath;
    std::string outputPath;
    std::string plotlyPath;
    bool noReport = false;

    auto* run = app.add_subcommand("run", "Run an assessment from a JSON configuration");
    run->add_option("config", configPath, "Assessment configuration JSON")->required();
    run->add_option("--out,-o", outputPath, "Output directory for report and audit files");
    run->add_option("--plotly", plotlyPath, "Path to vendored plotly.min.js");
    run->add_flag("--no-report", noReport, "Skip HTML report generation");

    std::string validatePath;
    auto* validate = app.add_subcommand("validate", "Validate a configuration without running");
    validate->add_option("config", validatePath, "Assessment configuration JSON")->required();

    auto* verify = app.add_subcommand("verify", "Run the analytical verification suite (AV1-AV10)");

    auto* info = app.add_subcommand("info", "Show software and environment information");

    CLI11_PARSE(app, argc, argv);

    if (*info) {
        std::cout << hsa::kApplicationName << " " << hsa::kApplicationVersion << "\n";
        std::cout << "Standard: " << hsa::kBuildStandard << "\n";
        std::cout << "Schema version: " << hsa::kSchemaVersion << "\n";
        std::cout << "Executable: " << exePath.string() << "\n";
        return 0;
    }

    if (*verify) {
        const auto report = hsa::BenchmarkRunner::runCoreVerification();
        for (const auto& item : report.cases) {
            std::cout << item.id << "  " << hsa::BenchmarkRunner::statusName(item.status)
                      << "  " << item.name << "\n";
            std::cout << "      expected: " << item.expected << "\n";
            std::cout << "      actual:   " << item.actual << "\n";
        }
        std::cout << "\n" << report.passed << " passed, " << report.failed << " failed, "
                  << report.notRun << " not run\n";
        return report.allPassed() ? 0 : 1;
    }

    if (*validate) {
        auto loaded = hsa::executeAssessmentFile(validatePath);
        if (!loaded) {
            printError(loaded.error());
            return 2;
        }
        std::cout << "Configuration and dataset are valid.\n";
        std::cout << "  Project: " << loaded.value().result.configuration.project_name << "\n";
        std::cout << "  Samples: " << loaded.value().result.sample_count << "\n";
        return 0;
    }

    if (*run) {
        auto executed = hsa::executeAssessmentFile(configPath);
        if (!executed) {
            printError(executed.error());
            return 2;
        }
        const auto& result = executed.value().result;
        printReportSummary(result);

        if (!noReport) {
            const auto plotly = findPlotly(plotlyPath, exePath);
            if (plotly.empty()) {
                std::cerr << "warning: vendored plotly.min.js was not found; the HTML report "
                             "was not generated. Use --plotly to point at the file.\n";
            } else {
                std::filesystem::path out = outputPath.empty()
                                                ? std::filesystem::current_path() / "reports" /
                                                      result.assessment_id
                                                : std::filesystem::path(outputPath);
                hsa::ReportOptions options;
                options.outputDirectory = out;
                options.plotlyScriptPath = plotly;
                options.reportTitle = "HSA-UQ Assessment Report";
                options.verification = hsa::BenchmarkRunner::runCoreVerification();
                auto report = hsa::ReportGenerator::generate(result, executed.value().dataset.dataset,
                                                             options);
                if (!report) {
                    printError(report.error());
                    return 3;
                }
                std::cout << "  Report: " << report.value().html.string() << "\n";
                std::cout << "  Results JSON: " << report.value().resultsJson.string() << "\n";
                std::cout << "  Deterministic audit: "
                          << report.value().deterministicAudit.string() << "\n";
            }
        }
        return 0;
    }

    std::cout << app.help() << "\n";
    return 0;
}
