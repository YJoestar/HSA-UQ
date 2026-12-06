#include "hsa/fea.hpp"
#include "hsa/fea_execution_service.hpp"
#include "hsa/report.hpp"
#include "hsa/repositories.hpp"
#include "hsa/verification.hpp"
#include "hsa/version.hpp"

#include <CLI/CLI.hpp>

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <limits>
#include <string>

using namespace hsa;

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

void runInteractiveMenu(const std::filesystem::path& exePath) {
    for (;;) {
        std::cout << "\nHSA-UQ menu interactif\n"
                  << "1. Valider une configuration\n"
                  << "2. Executer une evaluation\n"
                  << "3. Afficher les informations\n"
                  << "4. Executer la verification AV1-AV10\n"
                  << "5. Etat Gmsh / CalculiX\n"
                  << "6. Quitter\n"
                  << "Selection: " << std::flush;

        int choice = 0;
        if (!(std::cin >> choice)) {
            if (std::cin.eof()) {
                std::cout << "\nFin d'entree: fermeture du menu.\n";
                return;
            }
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Selection invalide. Entrez un nombre entre 1 et 6.\n";
            continue;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        if (choice == 6) {
            std::cout << "Fermeture de HSA-UQ.\n";
            return;
        }

        if (choice == 1 || choice == 2) {
            std::cout << "Chemin de la configuration JSON: " << std::flush;
            std::string path;
            if (!std::getline(std::cin, path) || path.empty()) {
                if (std::cin.eof()) {
                    std::cout << "\nFin d'entree: fermeture du menu.\n";
                    return;
                }
                std::cout << "Chemin vide.\n";
                continue;
            }

            auto executed = hsa::executeAssessmentFile(path);
            if (!executed) {
                printError(executed.error());
                continue;
            }
            if (choice == 1) {
                std::cout << "Configuration et jeu de donnees valides.\n";
                std::cout << "  Projet: "
                          << executed.value().result.configuration.project_name << "\n";
                std::cout << "  Echantillons: " << executed.value().result.sample_count << "\n";
                continue;
            }

            const auto& assessment = executed.value().result;
            printReportSummary(assessment);
            const auto plotly = findPlotly({}, exePath);
            if (plotly.empty()) {
                std::cout << "Aucun rapport HTML: plotly.min.js introuvable.\n";
                continue;
            }
            std::filesystem::path out =
                std::filesystem::current_path() / "reports" / assessment.assessment_id;
            hsa::ReportOptions options;
            options.outputDirectory = out;
            options.plotlyScriptPath = plotly;
            options.reportTitle = "HSA-UQ Assessment Report";
            options.verification = hsa::BenchmarkRunner::runCoreVerification();
            auto report = hsa::ReportGenerator::generate(
                assessment, executed.value().dataset.dataset, options);
            if (!report) {
                printError(report.error());
            } else {
                std::cout << "  Rapport: " << report.value().html.string() << "\n";
            }
            continue;
        }

        if (choice == 3) {
            std::cout << hsa::kApplicationName << " " << hsa::kApplicationVersion << "\n";
            std::cout << "Standard: " << hsa::kBuildStandard << "\n";
            std::cout << "Schema: " << hsa::kSchemaVersion << "\n";
            continue;
        }

        if (choice == 4) {
            const auto report = hsa::BenchmarkRunner::runCoreVerification();
            for (const auto& item : report.cases) {
                std::cout << item.id << "  "
                          << hsa::BenchmarkRunner::statusName(item.status) << "  "
                          << item.name << "\n";
            }
            std::cout << report.passed << " passed, " << report.failed << " failed, "
                      << report.notRun << " not run\n";
            continue;
        }

        if (choice == 5) {
            FEAExecutionService svc;
            std::cout << "CalculiX: "
                      << (svc.solverAvailable() ? svc.solverPath() : "not found") << "\n";
            std::cout << "Gmsh: "
                      << (svc.mesherAvailable() ? svc.mesherPath() : "not found") << "\n";
            continue;
        }

        std::cout << "Selection invalide. Entrez un nombre entre 1 et 6.\n";
    }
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
    bool interactive = false;
    app.add_flag("--interactive", interactive, "Open the interactive terminal menu");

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

    // ------------------------------------------------------------------
    // FEA subcommands
    // ------------------------------------------------------------------
    auto* fea = app.add_subcommand("fea", "Finite-element integration with CalculiX");

    std::string feaInpFile;
    int feaRunNumber = 0;
    bool feaWithFillet = true;
    std::string feaMesh = "medium";
    std::string feaMethod = "linear";
    std::string feaDistance = "nominal";
    auto* feaRun = fea->add_subcommand("run", "Run a single CalculiX analysis");
    feaRun->add_option("inp", feaInpFile, "Path to CalculiX input deck (.inp)")->required();
    feaRun->add_option("--run", feaRunNumber, "Run number for the experiment log");
    feaRun->add_flag("--fillet", feaWithFillet, "Model with weld fillet");
    feaRun->add_flag("--no-fillet", feaWithFillet, "Model without weld fillet");
    feaRun->add_option("--mesh", feaMesh, "Mesh density: coarse, medium, refined");
    feaRun->add_option("--method", feaMethod, "Extrapolation method: linear, quadratic");
    feaRun->add_option("--distance", feaDistance, "Reference distance: nominal, lower, upper");

    std::string feaFrdFile;
    std::vector<int> feaNodeTags;
    auto* feaParse = fea->add_subcommand("parse", "Parse nodal stress from .frd file");
    feaParse->add_option("frd", feaFrdFile, "Path to CalculiX .frd output file")->required();
    feaParse->add_option("--node,-n", feaNodeTags, "Node tag(s) to extract stress for")->required();

    std::string feaExperimentDir;
    auto* feaTwelve = fea->add_subcommand("twelve-run", "Execute the twelve-run experiment matrix");
    feaTwelve->add_option("dir", feaExperimentDir,
                          "Experiment directory containing .inp decks")->required();

    auto* feaStatus = fea->add_subcommand("status", "Show CalculiX solver status");

    CLI11_PARSE(app, argc, argv);

    if (interactive) {
        runInteractiveMenu(exePath);
        return 0;
    }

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

    // ------------------------------------------------------------------
    // FEA subcommands
    // ------------------------------------------------------------------
    if (*feaStatus) {
        FEAExecutionService svc;
        std::cout << "CalculiX solver: "
                  << (svc.solverAvailable() ? "available" : "not found") << "\n";
        if (svc.solverAvailable()) {
            std::cout << "  Path: " << svc.solverPath() << "\n";
            std::cout << "  Version: " << svc.solverVersion() << "\n";
        }
        std::cout << "Gmsh mesher: "
                  << (svc.mesherAvailable() ? "available" : "not found") << "\n";
        if (svc.mesherAvailable()) {
            std::cout << "  Path: " << svc.mesherPath() << "\n";
        }
        return 0;
    }

    if (*feaRun) {
        FEAExecutionService svc;
        if (!svc.solverAvailable()) {
            std::cerr << "error [InternalError] CalculiX solver (ccx) not found\n";
            return 2;
        }

        FEARun run;
        run.run_number = feaRunNumber;
        run.mesh = (feaMesh == "coarse")  ? FEMeshDensity::Coarse
                   : (feaMesh == "refined") ? FEMeshDensity::Refined
                                            : FEMeshDensity::Medium;
        run.with_fillet = feaWithFillet;
        run.method = feaMethod;
        run.distance = feaDistance;

        try {
            auto result = svc.runCalculix(feaInpFile, run);
            if (!result) {
                printError(result.error());
                return 2;
            }
            const auto& r = result.value();
            std::cout << "FEA run " << r.run_number << ":\n";
            std::cout << "  Status: "
                      << (r.status == FEAStatus::Completed ? "completed" : "failed") << "\n";
            std::cout << "  Exit code: " << r.ccx_exit_code << "\n";
            std::cout << "  INP: " << r.inp_path << "\n";
            std::cout << "  FRD: " << (r.frd_path.empty() ? "<none>" : r.frd_path) << "\n";
            std::cout << "  Stress samples: " << r.stress_samples.size() << "\n";
            std::cout << "  Hot-spot stress: " << r.hot_spot_stress_mpa << " MPa\n";
        } catch (const std::exception& ex) {
            std::cerr << "error [InternalError] FEA execution failed: " << ex.what() << "\n";
            return 2;
        }
        return 0;
    }

    if (*feaParse) {
        FEAExecutionService svc;
        auto result = svc.parseFrdStress(feaFrdFile, feaNodeTags);
        if (!result) {
            printError(result.error());
            return 2;
        }
        std::cout << "Parsed stress from " << feaFrdFile << ":\n";
        for (const auto& s : result.value()) {
            std::cout << "  Node " << s.node_tag
                      << "  S11=" << s.s11_mpa << " S22=" << s.s22_mpa
                      << " S33=" << s.s33_mpa
                      << " S12=" << s.s12_mpa << " S13=" << s.s13_mpa
                      << " S23=" << s.s23_mpa << " MPa\n";
        }
        return 0;
    }

    if (*feaTwelve) {
        FEAExecutionService svc;
        if (!svc.solverAvailable()) {
            std::cerr << "error [InternalError] CalculiX solver (ccx) not found\n";
            return 2;
        }
        auto result = svc.runTwelveRunExperiment(feaExperimentDir);
        if (!result) {
            printError(result.error());
            return 2;
        }
        const auto& study = result.value();
        std::cout << "Twelve-run experiment: " << study.title << "\n";
        std::cout << "  Completed: " << study.completedCount() << " / "
                  << study.runs.size() << "\n";
        std::cout << "  Failed: " << study.failedCount() << "\n";
        for (const auto& run : study.runs) {
            std::cout << "  Run " << run.run_number << " (mesh="
                      << (run.mesh == FEMeshDensity::Coarse ? "coarse"
                          : run.mesh == FEMeshDensity::Refined ? "refined"
                                                               : "medium")
                      << ", fillet=" << (run.with_fillet ? "yes" : "no")
                      << ", method=" << run.method
                      << ", distance=" << run.distance
                      << ", status="
                      << (run.status == FEAStatus::Completed ? "completed" : "failed")
                      << ", stress=" << run.hot_spot_stress_mpa << " MPa)\n";
        }
        return 0;
    }

    std::cout << app.help() << "\n";
    return 0;
}
