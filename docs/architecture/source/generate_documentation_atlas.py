#!/usr/bin/env python3
"""Generate the numbered HSA-UQ architecture portfolio set.

The existing atlas in ``generate_architecture_atlas.py`` remains the
authoritative named atlas.  This script adds the numbered 01-20 family used by
the root README and the architecture catalog.  Nine numbered diagrams are
re-rendered from the existing source-backed builders into a temporary folder
and copied under their numbered names; the remaining diagrams are defined in
this file using the same ``Diagram`` helper and palette.

Every declaration below is tied to a repository source file or to the observed
build/runtime structure.  Run from the repository root:

    python docs/architecture/source/generate_documentation_atlas.py
"""

from __future__ import annotations

import argparse
import shutil
import sys
import tempfile
from pathlib import Path

import matplotlib

matplotlib.use("Agg")

import matplotlib.pyplot as plt

SOURCE_DIR = Path(__file__).resolve().parent
if str(SOURCE_DIR) not in sys.path:
    sys.path.insert(0, str(SOURCE_DIR))

from generate_architecture_atlas import (  # noqa: E402
    AMBER,
    BLUE,
    INK,
    PAPER,
    SLATE,
    TEAL,
    WHITE,
    Diagram,
    build_assessment_components,
    build_assessment_object_model,
    build_container_view,
    build_data_lineage,
    build_dependency_layers,
    build_domain_map,
    build_quality_test_map,
    build_reporting_audit_flow,
    build_system_context,
)

ROOT = Path(__file__).resolve().parents[3]
DEFAULT_OUTPUT = ROOT / "docs" / "assets" / "architecture"


def build_stress_processing(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "05-stress-processing",
        "Stress-history processing and hot-spot extrapolation",
        "Implemented numerical pipeline | Reference sampling, weighted extrapolation and thickness correction",
        "Evidence: src/domain/pipeline.cpp, stress_history.cpp, extrapolation.cpp, thickness.cpp. "
        "Each stage returns Result<T, Error>; configuration validation happens before this pipeline.",
    )
    diagram.group(1, 4, 93, 56, "Per-sample implementation in runPipeline()", TEAL)
    diagram.box(4, 45, 22, 11, "StressDataset", "time_s + mapped columns;\nsampled or reversal input", "file")
    diagram.box(33, 45, 24, 11, "ExtrapolationStrategy", "linear or quadratic;\ncomputeWeights(ratios)", "domain")
    diagram.box(64, 45, 22, 11, "ExtrapolationSpec", "method + ratios;\nvalidated before use", "file")
    diagram.box(33, 27, 24, 11, "Weighted accumulation", "sigma_hs = sum(w_j*sigma_j);\nwritten to history", "domain")
    diagram.box(4, 9, 22, 11, "Uncorrected history", "per-sample hot-spot stress;\nmin/max and range", "file")
    diagram.box(33, 9, 24, 11, "ThicknessCorrection", "t_ref and n_t; factor only\nwhen t > t_ref", "domain")
    diagram.box(64, 9, 22, 11, "Corrected history", "sigma_corr = sigma_hs * factor;\nmin/max and range", "file")
    diagram.box(64, 27, 22, 11, "PipelineResult", "histories,\nweights, extrema,\nreference stresses", "app")
    diagram.edge((26, 50), (33, 38), "sampleAtRatio", "dependency", (0, 1.0))
    diagram.edge((45, 45), (45, 38), "weights", "dependency", (4.5, 0))
    diagram.edge((64, 50), (57, 50), "method + ratios", "dependency", (0, 1.5))
    diagram.edge((45, 27), (26, 20), "writes", "dependency", (0, 1.0))
    diagram.edge((26, 14), (33, 14), "uncorrected", "association")
    diagram.edge((57, 14), (64, 14), "factor", "association")
    diagram.edge((57, 32), (64, 32), "weights", "dependency")
    diagram.edge((75, 20), (75, 27), "history", "dependency", (4.5, 0))
    diagram.box(4, 27, 22, 11, "Reference ratios", "0.4t, 0.9t, 1.0t, 1.4t;\nselection fixed by method", "file")
    diagram.edge((26, 32), (33, 32), "required ratios", "dependency", (0, 1.3))
    diagram.save(output_dir, preview_dir)


def build_fatigue_engine(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "06-fatigue-engine",
        "Rainflow counting, S-N evaluation and Miner damage",
        "Implemented fatigue chain | A corrected hot-spot history becomes cycles, lives and per-bin damage",
        "Evidence: src/domain/rainflow.cpp, sn_curve.cpp, damage.cpp. "
        "The four-point convention removes pairs; full cycles weight 1.0 and residual half cycles weight 0.5.",
    )
    diagram.group(1, 4, 93, 56, "Implemented fatigue calculations", TEAL)
    diagram.box(4, 45, 22, 11, "Corrected history", "sampled stress history\nor declared reversals", "file")
    diagram.box(31, 45, 24, 11, "RainflowCounter", "four-point pairs;\nfull = 1.0, half = 0.5", "domain")
    diagram.box(60, 45, 22, 11, "CycleHistogram", "bins + records;\nfull/half counts; reversals", "domain")
    diagram.box(87, 45, 10, 11, "SNCurve", "evaluate\n(range)", "domain")
    diagram.box(4, 26, 22, 11, "Conventions", "thesis_four_point;\nCA or VA", "file")
    diagram.box(31, 26, 24, 11, "CycleBin row", "range, mean, cycles;\nfull and half counts", "file")
    diagram.box(60, 26, 22, 11, "MinerDamageCalculator", "D = sum(n_k / N_k);\nper-bin contributions", "domain")
    diagram.box(87, 26, 10, 11, "DamageResult", "total D,\ncycles,\ncritical", "app")
    diagram.box(31, 8, 24, 11, "Contribution row", "range, mean, cycles,\nN_k, D_k, branch", "file")
    diagram.box(60, 8, 22, 11, "Design index", "D >= 1 is a design index,\nnot a failure threshold.", "warning")
    diagram.edge((26, 50), (31, 50), "samples", "dependency")
    diagram.edge((55, 50), (60, 50), "returns", "dependency")
    diagram.edge((92, 45), (82, 37), "N(range)", "dependency", (0, 1.2))
    diagram.edge((71, 45), (71, 37), "bins", "dependency", (4.5, 0))
    diagram.edge((82, 31), (87, 31), "returns", "dependency")
    diagram.edge((71, 26), (71, 19), "per_bin", "association", (4.5, 0))
    diagram.edge((26, 34), (31, 46), "selected convention", "dependency", (0, 1.2))
    diagram.save(output_dir, preview_dir)


def build_sensitivity_architecture(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "07-sensitivity-architecture",
        "Reference-distance robustness and mesh-study sensitivity",
        "Two implemented and separate sensitivity mechanisms | Deterministic sweeps are not probabilistic uncertainty",
        "Evidence: include/hsa/robustness.hpp, mesh_study.hpp, src/domain/robustness.cpp, mesh_study.cpp. "
        "Robustness results are stored per method; the mesh study is attached to the report by ProjectModel.",
    )
    diagram.group(1, 35, 98, 25, "Reference-distance robustness", BLUE)
    diagram.box(4, 46, 22, 11, "AssessmentConfiguration", "RobustnessSpec; intervals;\nsamples_per_axis", "file")
    diagram.box(31, 46, 24, 11, "RobustnessStudy::run", "samples intervals;\nreruns the pipeline", "domain")
    diagram.box(60, 46, 20, 11, "RobustnessSample", "ratios, stress range,\ndamage, nominal/corner", "domain")
    diagram.box(85, 46, 12, 11, "RobustnessResult", "bounds,\ncontainment,\nwarnings", "app")
    diagram.box(60, 35, 25, 9.5, "AssessmentResult", "vector<RobustnessResult>", "app")
    diagram.group(1, 4, 98, 30, "Mesh-study sensitivity (separate analysis)", AMBER)
    diagram.box(4, 19, 22, 12, "MeshStudyData", "levels, sizes, stresses;\norigin + solver provenance", "file")
    diagram.box(31, 19, 24, 12, "MeshStudyAnalyzer", "compare levels; monotonicity;\nrelative changes", "domain")
    diagram.box(60, 19, 20, 12, "GCIAnalysis", "gated apparent order and GCI;\nreason and warnings", "domain")
    diagram.box(85, 19, 12, 12, "MeshStudyResult", "comparisons,\nGCI, notes", "app")
    diagram.box(60, 5, 25, 9, "Report input", "optional MeshStudyResult;\nattached by ProjectModel", "file")
    diagram.edge((26, 51.5), (31, 51.5), "spec", "dependency")
    diagram.edge((55, 51.5), (60, 51.5), "0..*", "dependency")
    diagram.edge((85, 51.5), (80, 51.5), "0..*", "composition")
    diagram.edge((85, 45), (91, 46), "per method", "composition", (0, -1.2))
    diagram.edge((26, 25), (31, 25), "input", "dependency")
    diagram.edge((55, 25), (60, 25), "computes", "dependency")
    diagram.edge((80, 25), (85, 25), "combined", "dependency")
    diagram.edge((91, 19), (85, 14), "optional", "association", (0, 1.2))
    diagram.save(output_dir, preview_dir)


def build_io_architecture(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "08-io-architecture",
        "Input/output ports and artifact boundary",
        "File-based I/O and serialization | Parsing returns Result<T, Error>; reporting is a caller responsibility",
        "Evidence: include/hsa/repositories.hpp, configuration_json.hpp, csv_io.hpp, serialization.hpp, audit.hpp; "
        "src/infrastructure/ and src/reporting/. No network service is involved.",
    )
    diagram.group(1, 4, 98, 56, "Local file and process boundary", SLATE)
    diagram.box(4, 45, 22, 11, "ConfigurationRepository", "load JSON;\nresolve configuration path", "file")
    diagram.box(4, 26, 22, 11, "DatasetRepository", "CSV header/shape;\nStressDataset; SHA-256", "file")
    diagram.box(31, 45, 20, 11, "JSON parser", "typed fields;\nschema/version checks", "file")
    diagram.box(31, 26, 20, 11, "CSV parser", "CsvTable;\nfinite values; time order", "file")
    diagram.box(56, 36, 20, 13, "AssessmentService", "validates configuration\nand computes results", "app")
    diagram.box(82, 45, 14, 11, "Serialization", "results JSON;\nhistory/cycle/\ndamage CSV", "file")
    diagram.box(82, 25, 14, 14.5, "AuditLogger", "deterministic +\nvolatile records", "file")
    diagram.box(56, 9, 20, 12, "ReportGenerator", "writes offline HTML;\nvendored Plotly license", "app")
    diagram.box(82, 6, 14, 13, "Artifacts", "results.json,\nCSVs, audit JSON,\nreport.html", "file")
    diagram.edge((26, 50), (31, 50), "parse", "dependency")
    diagram.edge((26, 31), (31, 31), "parse", "dependency")
    diagram.edge((51, 50), (56, 45), "config", "dependency", (0, 1.2))
    diagram.edge((51, 31), (56, 40), "dataset", "dependency", (0, 1.2))
    diagram.edge((76, 45), (82, 50), "result + dataset", "dependency", (-2.0, 5.5))
    diagram.edge((76, 40), (82, 31), "audit", "dependency", (0, 1.0))
    diagram.edge((66, 36), (66, 21), "result + dataset", "dependency", (4.5, 0))
    diagram.edge((76, 15), (82, 12), "writes", "dependency", (0, 1.2))
    diagram.edge((89, 26), (89, 17), "writes", "dependency", (4.0, 0))
    diagram.save(output_dir, preview_dir)


def build_desktop_architecture(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "10-desktop-architecture",
        "Qt desktop application structure",
        "Presentation and in-process orchestration | Pages share ProjectModel; only the refined FEA path uses QProcess",
        "Evidence: src/gui/main_window.cpp, project_model.cpp, pages.hpp, pages.cpp, mesh_viewer.cpp, theme/. "
        "The normal Run Assessment action is synchronous.",
    )
    diagram.group(1, 30, 98, 30, "Qt 6 Widgets presentation", BLUE)
    diagram.box(4, 45, 20, 12, "MainWindow", "sidebar, QStackedWidget,\nmenus, themes", "app")
    diagram.box(29, 45, 24, 12, "ProjectModel", "draft configuration,\ndataset, result, history", "app")
    diagram.box(58, 45, 18, 12, "PageWidget", "shared model pointer;\nrefresh(); navigation", "app")
    diagram.box(80, 45, 16, 12, "MeshViewerDialog", "wireframe .inp\nviewer", "app")
    diagram.box(4, 31, 22, 10, "Setup pages", "Overview, Import,\nConfiguration", "app")
    diagram.box(30, 31, 26, 10, "Assessment pages", "Run, Results, Sensitivity,\nMeshStudy, Benchmark, History", "app")
    diagram.box(60, 31, 16, 10, "FEAPage", "process monitor;\nrunRefinedWorkflow", "app")
    diagram.box(4, 15, 22, 11, "AssessmentService", "in-process, synchronous\nassessment run", "domain")
    diagram.box(30, 15, 26, 11, "AssessmentResult", "methods, robustness,\nhashes, warnings", "domain")
    diagram.box(60, 15, 16, 11, "QProcess", "python -u pipeline.py\nrefined ...", "warning")
    diagram.box(80, 15, 16, 11, "FEA artifacts", "model.inp, .frd,\nCSV/config, result", "file")
    diagram.edge((24, 51), (29, 51), "owns", "composition")
    diagram.edge((53, 51), (58, 51), "passed to", "association")
    diagram.edge((15, 45), (15, 41), "creates", "dependency", (4.5, 0))
    diagram.edge((43, 45), (43, 41), "shared state", "association", (4.5, 0))
    diagram.edge((68, 45), (68, 41), "opens", "dependency", (4.5, 0))
    diagram.edge((43, 31), (43, 26), "run()", "dependency", (4.5, 0))
    diagram.edge((15, 31), (15, 26), "edits draft", "association", (4.5, 0))
    diagram.edge((68, 31), (68, 26), "starts", "message", (4.5, 0))
    diagram.edge((26, 20), (30, 20), "returns", "association")
    diagram.edge((30, 37), (26, 21), "UI thread", "dependency", (0, 1.0))
    diagram.edge((76, 20), (80, 20), "writes", "message")
    diagram.edge((60, 26), (26, 26), "stdout / stderr", "message", (0, 1.2))
    diagram.save(output_dir, preview_dir)


def build_cli_architecture(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "11-cli-architecture",
        "Command-line interface structure",
        "CLI11 dispatch | Assessment commands reuse the same repositories and AssessmentService as the desktop app",
        "Evidence: src/cli/main.cpp, CMakeLists.txt. "
        "Exit codes distinguish argument errors, input/assessment errors and successful execution.",
    )
    diagram.group(1, 4, 98, 56, "hsa-uq-cli process", BLUE)
    diagram.box(4, 2, 19, 53, "hsa-uq-cli", "CLI11 application;\nexit codes;\nhelp/version", "app")
    diagram.box(28, 46, 18, 8, "info", "software and\nenvironment", "app")
    diagram.box(28, 35, 18, 8, "verify", "AV1-AV10\nverification suite", "app")
    diagram.box(28, 24, 18, 8, "validate", "load and validate\nconfiguration", "app")
    diagram.box(28, 13, 18, 8, "run", "assessment and\noptional report", "app")
    diagram.box(28, 2, 18, 8, "fea", "run / parse /\ntwelve-run / status", "app")
    diagram.box(50, 14, 20, 12, "executeAssessmentFile", "config + CSV loading;\ninput hashes", "domain")
    diagram.box(50, 2, 20, 10, "FEAExecutionService", "solver availability;\nstudy execution", "domain")
    diagram.box(76, 14, 20, 14, "AssessmentService", "validates and runs\nselected methods and\nrobustness", "domain")
    diagram.box(76, 32, 20, 10, "ReportGenerator", "HTML, JSON/CSV,\naudit outputs", "app")
    diagram.box(50, 27, 20, 10, "Results", "summary printed;\nartifacts unless\n--no-report", "file")
    diagram.edge((23, 50), (28, 50), "cmd", "dependency", (0, 1.2))
    diagram.edge((23, 39), (28, 39), "cmd", "dependency", (0, 1.2))
    diagram.edge((23, 28), (28, 28), "cmd", "dependency", (0, 1.2))
    diagram.edge((23, 17), (28, 17), "cmd", "dependency", (0, 1.2))
    diagram.edge((23, 6), (28, 6), "cmd", "dependency", (0, 1.2))
    diagram.edge((46, 17), (50, 19), "run", "dependency")
    diagram.edge((46, 6), (50, 7), "run", "dependency")
    diagram.edge((70, 19), (76, 21), "run", "dependency", (0, 1.0))
    diagram.edge((86, 28), (86, 32), "renders", "dependency", (4.0, 0))
    diagram.edge((76, 20), (70, 32), "summary", "dependency", (0, 1.0))
    diagram.edge((76, 34), (70, 37), "artifacts", "dependency", (0, 1.0))
    diagram.save(output_dir, preview_dir)


def build_fea_integration_architecture(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "12-fea-integration-architecture",
        "Refined FEA-to-fatigue integration",
        "External Gmsh/CalculiX orchestration | The GUI launches Python; Python calls the HSA-UQ CLI",
        "Evidence: src/gui/pages.cpp, fea/pipeline.py, postprocess.py, extract_stress.py, connect_to_fatigue.py, "
        "src/cli/main.cpp. The generated 570-sample history is a synthetic proportional scaling, not measured loading.",
    )
    diagram.group(1, 4, 98, 56, "Asynchronous refined workflow", AMBER)
    diagram.box(4, 45, 19, 11, "FEAPage", "Run refined case;\nweld model; live log", "app")
    diagram.box(28, 45, 19, 11, "QProcess", "python -u pipeline.py\nrefined ...", "warning")
    diagram.box(52, 45, 20, 11, "pipeline.py", "mesh, solve, postprocess;\nunbuffered output", "external")
    diagram.box(77, 48, 19, 9, "Gmsh", "2D quadrilateral\nsurface mesh", "external")
    diagram.box(77, 35, 19, 9, "CalculiX", "C3D20R solve", "external")
    diagram.box(52, 26, 20, 12, "postprocess.py", "recover reference\nstresses from .frd", "external")
    diagram.box(28, 26, 19, 12, "connect_to_fatigue.py", "generated CSV + config;\nproportional lambda(t)", "external")
    diagram.box(4, 26, 19, 12, "hsa-uq-cli --no-report", "AssessmentService;\nfatigue result", "app")
    diagram.box(52, 8, 20, 11, "Workflow artifacts", "model.inp, .frd, CSV,\nconfig, results", "file")
    diagram.box(28, 8, 19, 11, "MeshViewerDialog", "reads model.inp;\nwireframe only", "app")
    diagram.edge((23, 50), (28, 50), "start()", "message")
    diagram.edge((47, 50), (52, 50), "spawn", "message")
    diagram.edge((72, 52), (77, 52), "mesh", "message")
    diagram.edge((72, 48), (77, 39), "deck + solve", "message", (0, 1.1))
    diagram.edge((77, 37), (72, 34), ".frd", "message", (0, 1.2))
    diagram.edge((62, 45), (62, 38), "postprocess", "message", (4.0, 0))
    diagram.edge((52, 32), (47, 32), "stresses", "message", (0, 1.1))
    diagram.edge((28, 32), (23, 32), "CSV + config", "message")
    diagram.edge((14, 26), (52, 19), "result", "message", (0, 1.0))
    diagram.edge((52, 13), (47, 13), "opens", "dependency")
    diagram.edge((62, 19), (62, 26), "reads", "message", (4.0, 0))
    diagram.edge((52, 48), (47, 50), "stdout / stderr", "message", (0, -7.0))
    diagram.edge((28, 47), (23, 49), "finished", "message", (0, 1.1))
    diagram.save(output_dir, preview_dir)


def build_domain_class_model(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "13-domain-class-model",
        "Domain object model overview",
        "UML class view | Selected source-backed classes and return types, not a complete API listing",
        "Evidence: include/hsa/*.hpp. Classes are orchestrated by the free function runPipeline() and AssessmentService; "
        "arrows show selected dependencies, not global ownership.",
    )
    diagram.class_box(
        2, 45, 24, 15, "StressDataset",
        ["time + column vectors", "provenance label"],
        ["sampleAtRatio()", "addWeightedSamplesAtRatio()"],
    )
    diagram.class_box(
        29, 45, 26, 15, "ExtrapolationStrategy",
        ["id(); nominalRatios()", "requiredPointCount()"],
        ["computeWeights(ratios)", "extrapolate(points)"],
        stereotype="abstract",
    )
    diagram.class_box(
        58, 45, 18, 15, "ThicknessCorrection",
        ["t_ref_mm; n_t", "appliesTo(t)"],
        ["factor(t)", "correctStress(...)"],
    )
    diagram.class_box(
        79, 45, 18, 15, "SNCurve",
        ["SNParameters", "C1; C2; knee; cut-off"],
        ["evaluate(range)"],
    )
    diagram.class_box(
        2, 24, 24, 15, "RainflowCounter",
        ["RainflowConvention"],
        ["countSamples()", "countReversals()"],
    )
    diagram.class_box(
        29, 24, 26, 15, "CycleHistogram",
        ["bins; records", "full/half; reversals"],
        ["buildHistogram(...)"],
    )
    diagram.class_box(
        58, 24, 18, 15, "MinerDamageCalculator",
        ["no persistent state"],
        ["compute(histogram, curve)"],
    )
    diagram.class_box(
        79, 24, 18, 15, "DamageResult",
        ["total_damage", "per_bin; critical"],
        [],
    )
    diagram.class_box(
        2, 3, 24, 15, "RobustnessStudy",
        ["intervals; options"],
        ["run(dataset, strategy, ...)"],
    )
    diagram.class_box(
        29, 3, 26, 15, "MeshStudyAnalyzer",
        ["mesh levels"],
        ["analyze(data)", "gridConvergenceIndex(...)"],
    )
    diagram.class_box(
        58, 3, 18, 15, "MeshStudyResult",
        ["comparisons; GCI", "monotonic; notes"],
        [],
    )
    diagram.class_box(
        79, 3, 18, 15, "AssessmentResult",
        ["methods; robustness", "hashes; warnings"],
        ["primary()", "comparison()"],
    )
    diagram.edge((26, 52), (29, 52), "samples", "dependency", (0, -10.5))
    diagram.edge((26, 31), (29, 31), "returns", "dependency", (0, 1.4))
    diagram.edge((26, 10), (29, 10), "returns", "dependency", (0, 1.4))
    diagram.edge((55, 31), (58, 31), "consumed by", "dependency", (0, 10.5))
    diagram.edge((84, 45), (67, 39), "evaluated by", "dependency", (0, 1.0))
    diagram.edge((67, 24), (79, 24), "returns", "dependency", (0, -1.4))
    diagram.edge((55, 10), (58, 10), "returns", "dependency", (0, 1.4))
    diagram.save(output_dir, preview_dir)


def build_stress_class_model(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "14-stress-class-model",
        "Stress-history and extrapolation class model",
        "UML class view | Dataset columns, reference points, strategy inheritance and result values",
        "Evidence: include/hsa/stress_history.hpp, extrapolation.hpp, thickness.hpp; src/domain/. "
        "Inheritance uses open triangles; diamonds indicate by-value/vector ownership.",
    )
    diagram.class_box(
        2, 45, 24, 16.5, "StressDataset",
        ["time_: vector<double>", "columns_: vector<Column>", "provenance_label_"],
        ["sampleAtRatio()", "addWeightedSamplesAtRatio()"],
    )
    diagram.class_box(
        29, 45, 24, 16.5, "StressDataset::Column",
        ["name: string", "ratio_to_thickness: double", "values_mpa: vector<double>"],
        [],
    )
    diagram.class_box(
        56, 45, 20, 16.5, "ExtrapolationWeights",
        ["method; ratios; weights", "exact_rational", "nominal_configuration"],
        ["sum()"],
    )
    diagram.class_box(
        79, 45, 19, 16.5, "ReferencePoint",
        ["ratio_to_thickness", "stress_mpa"],
        [],
    )
    diagram.class_box(
        2, 26, 24, 16.5, "ExtrapolationStrategy",
        ["id(); nominalRatios()", "requiredPointCount()"],
        ["computeWeights()", "extrapolate()"],
        stereotype="abstract",
    )
    diagram.class_box(
        29, 26, 24, 16.5, "StressSample",
        ["time_s: double", "values_mpa: vector<double>"],
        [],
    )
    diagram.class_box(
        56, 26, 20, 16.5, "ExtrapolationResult",
        ["hot_spot_stress_mpa", "slope_mpa_per_ratio", "method; reference_points"],
        ["applied_weights"],
    )
    diagram.class_box(
        79, 26, 19, 16.5, "makeExtrapolationStrategy",
        ["factory function"],
        ["linear_iiw", "quadratic_iiw"],
        stereotype="factory",
    )
    diagram.class_box(
        2, 4, 24, 16.5, "LinearExtrapolation",
        ["nominalRatios: 0.4, 1.0", "requiredPointCount: 2"],
        ["computeWeights()"],
    )
    diagram.class_box(
        29, 4, 24, 16.5, "QuadraticExtrapolation",
        ["nominalRatios: 0.4, 0.9, 1.4", "requiredPointCount: 3"],
        ["computeWeights()"],
    )
    diagram.class_box(
        56, 4, 20, 16.5, "ThicknessCorrection",
        ["t_ref_mm; n_t", "appliesTo(t)"],
        ["factor(t)", "correctStress(...)"],
    )
    diagram.box(
        79, 4, 19, 16, "runPipeline()", "Free function: weights, sampled history,\nthickness factor, rainflow and damage.", "domain"
    )
    diagram.edge((26, 52), (29, 52), "1..*", "composition", (0, 1.4))
    diagram.edge((14, 45), (38, 37), "sample(i)", "dependency", (0, 1.0))
    diagram.edge((14, 18), (14, 26), "", "inheritance", (4.5, 0))
    diagram.edge((41, 18), (41, 26), "", "inheritance", (4.5, 0))
    diagram.edge((26, 39), (56, 39), "extrapolate", "dependency", (0, 1.2))
    diagram.edge((66, 40), (66, 45), "applied_weights", "association", (4.5, 0))
    diagram.edge((76, 33), (79, 33), "creates", "dependency", (0, 1.2))
    diagram.edge((76, 40), (82, 45), "0..*", "composition", (0, 1.2))
    diagram.edge((66, 18), (66, 26), "applied by", "association", (4.5, 0))
    diagram.save(output_dir, preview_dir)


def build_sensitivity_class_model(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "16-sensitivity-class-model",
        "Robustness and mesh-study class model",
        "UML class view | Deterministic reference-distance samples and separately attached mesh-study evidence",
        "Evidence: include/hsa/robustness.hpp, mesh_study.hpp; src/domain/robustness.cpp, mesh_study.cpp. "
        "RobustnessResult is stored in AssessmentResult; MeshStudyResult is attached to the report by ProjectModel.",
    )
    diagram.class_box(
        1, 45, 22, 14, "DistanceInterval",
        ["nominal; lower; upper", "enabled"],
        ["isNominalOnly()"],
    )
    diagram.class_box(
        26, 45, 22, 11, "RobustnessOptions", ["samples_per_axis=3", "include_corners=true"], []
    )
    diagram.class_box(
        51, 45, 22, 14, "RobustnessSample",
        ["reference_ratios", "hot_spot_range_mpa; damage", "nominal; corner"],
        [],
    )
    diagram.class_box(
        76, 45, 22, 14, "RobustnessResult",
        ["intervals; nominal; samples", "damage/stress bounds", "containment; warnings"],
        [],
    )
    diagram.class_box(
        1, 25, 22, 14, "RobustnessStudy",
        ["static run(...)"],
        ["pipeline reruns"],
    )
    diagram.class_box(
        26, 25, 22, 12, "MeshLevel",
        ["name; characteristic_size_mm", "hot_spot_stress_mpa", "provenance"],
        [],
    )
    diagram.class_box(
        51, 25, 22, 12, "MeshLevelComparison",
        ["relative_to_coarse_percent", "relative_to_previous", "monotonic_step"],
        [],
    )
    diagram.class_box(
        76, 25, 22, 12, "GCIAnalysis",
        ["available; reason", "apparent_order; GCI", "warnings"],
        [],
    )
    diagram.class_box(
        1, 5, 22, 14, "MeshStudyData",
        ["levels; origin; feaExecuted", "solver; solverVersion"],
        [],
    )
    diagram.class_box(
        26, 5, 22, 14, "MeshStudyAnalyzer",
        ["static analyze(data)"],
        ["gridConvergenceIndex()"],
    )
    diagram.class_box(
        51, 5, 22, 14, "MeshStudyResult",
        ["comparisons; monotonic", "coarse_to_fine_change", "gci; notes"],
        [],
    )
    diagram.box(
        76, 5, 22, 14, "Integration boundary", "RobustnessResult -> AssessmentResult.\nMeshStudyResult -> report input only.", "warning"
    )
    diagram.edge((23, 52), (26, 52), "0..*", "dependency", (0, 1.4))
    diagram.edge((23, 48), (26, 48), "options", "dependency", (0, 1.3))
    diagram.edge((20, 39), (51, 46), "returns 0..*", "dependency", (0, 1.2), 0.12)
    diagram.edge((48, 32), (51, 32), "compares", "dependency", (0, -10.0))
    diagram.edge((23, 18), (26, 26), "0..*", "composition", (0, 1.2))
    diagram.edge((62, 37), (76, 37), "gated", "dependency", (0, 1.4))
    diagram.edge((48, 12), (51, 12), "returns", "dependency", (0, 1.4))
    diagram.edge((73, 37), (73, 19), "combined", "dependency", (-1.0, -4.0))
    diagram.edge((62, 19), (62, 25), "0..*", "composition", (2.0, 0))
    diagram.edge((76, 31), (73, 14), "gci", "association", (-6.0, -1.2))
    diagram.edge((76, 45), (76, 19), "per method", "dependency", (2.5, -9.5), 0.12)
    diagram.edge((73, 12), (76, 12), "optional report", "association", (0, -9.5))
    diagram.save(output_dir, preview_dir)


def build_runtime_sequences(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "17-runtime-sequences",
        "Runtime paths through the implemented system",
        "Observed calls and process handoffs | CLI and desktop assessments share the C++ core; the FEA path is asynchronous",
        "Evidence: src/cli/main.cpp, src/gui/pages.cpp, project_model.cpp, fea/pipeline.py, connect_to_fatigue.py. "
        "Arrows are call/process handoffs, not a timing diagram. Only the external FEA workflow leaves the UI thread; "
        "the standard assessment remains synchronous.",
    )
    diagram.group(1, 43, 98, 17, "CLI file-based path", BLUE)
    diagram.box(3, 46, 17, 11, "hsa-uq-cli run", "CLI11 dispatch", "app")
    diagram.box(23, 46, 24, 11, "executeAssessmentFile", "config + CSV + hashes", "domain")
    diagram.box(50, 46, 15, 11, "Repositories", "JSON / CSV ports", "file")
    diagram.box(68, 46, 17, 11, "AssessmentService", "methods + robustness", "domain")
    diagram.box(88, 46, 10, 11, "Reports", "HTML/CSV", "app")
    diagram.edge((20, 51), (23, 51), "run", "message")
    diagram.edge((47, 51), (50, 51), "load", "message")
    diagram.edge((65, 51), (68, 51), "run", "message")
    diagram.edge((85, 51), (88, 51), "unless\n--no-report", "message", (0, -9.5))

    diagram.group(1, 24, 98, 17, "Desktop in-process path", BLUE)
    diagram.box(3, 27, 17, 10, "MainWindow / page", "user action", "app")
    diagram.box(23, 27, 17, 10, "ProjectModel", "run()", "app")
    diagram.box(43, 27, 20, 10, "AssessmentService", "synchronous", "domain")
    diagram.box(66, 27, 17, 10, "ResultsPage", "reads model", "app")
    diagram.box(86, 27, 11, 10, "Report", "optional", "file")
    diagram.edge((20, 32), (23, 32), "click", "message")
    diagram.edge((40, 32), (43, 32), "run", "message")
    diagram.edge((63, 32), (66, 32), "result", "message", (0, 9.5))
    diagram.edge((83, 32), (86, 32), "write", "message")

    diagram.group(1, 3, 98, 18, "Refined FEA path (asynchronous)", AMBER)
    diagram.box(2, 6, 14, 10, "FEAPage", "start", "app")
    diagram.box(18, 6, 14, 10, "QProcess", "python -u", "warning")
    diagram.box(34, 6, 15, 10, "pipeline.py", "mesh/solve", "external")
    diagram.box(51, 6, 16, 10, "Gmsh / CalculiX", "external tools", "external")
    diagram.box(69, 6, 15, 10, "CLI --no-report", "assessment", "app")
    diagram.box(86, 6, 11, 10, "Artifacts", "CSV/result", "file")
    diagram.edge((16, 11), (18, 11), "start", "message")
    diagram.edge((32, 11), (34, 11), "spawn", "message", (0, 10.5))
    diagram.edge((49, 11), (51, 11), "mesh+solve", "message", (0, 10.5))
    diagram.edge((67, 11), (69, 11), "CSV/config", "message", (0, 10.5))
    diagram.edge((84, 11), (86, 11), "result", "message", (0, 10.5))
    diagram.edge((25, 16), (9, 16), "stdout / finished", "message", (0, 1.2))
    diagram.save(output_dir, preview_dir)


NEW_BUILDERS = (
    build_stress_processing,
    build_fatigue_engine,
    build_sensitivity_architecture,
    build_io_architecture,
    build_desktop_architecture,
    build_cli_architecture,
    build_fea_integration_architecture,
    build_domain_class_model,
    build_stress_class_model,
    build_sensitivity_class_model,
    build_runtime_sequences,
)

# (builder, source stem, numbered stem)
ALIASES = (
    (build_system_context, "system-context", "01-system-context"),
    (build_container_view, "application-containers", "02-application-containers"),
    (build_dependency_layers, "dependency-layers", "03-dependency-layers"),
    (build_domain_map, "domain-subsystems", "04-domain-subsystems"),
    (build_assessment_components, "assessment-components", "09-assessment-components"),
    (build_assessment_object_model, "assessment-object-model", "15-assessment-class-model"),
    (build_reporting_audit_flow, "reporting-audit-flow", "18-reporting-audit"),
    (build_quality_test_map, "quality-test-map", "19-testing-qa"),
    (build_data_lineage, "data-lineage", "20-data-lifecycle"),
)


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out-dir", type=Path, default=DEFAULT_OUTPUT)
    parser.add_argument(
        "--preview-dir",
        type=Path,
        help="Optional directory for PNG previews used for visual review",
    )
    return parser.parse_args()


def main() -> None:
    args = parse_args()
    plt.rcParams.update(
        {
            "font.family": "DejaVu Sans",
            "font.size": 9,
            "svg.fonttype": "none",
            "svg.hashsalt": "hsa-uq-documentation-atlas",
        }
    )

    for builder in NEW_BUILDERS:
        builder(args.out_dir, args.preview_dir)

    with tempfile.TemporaryDirectory(prefix="hsa-uq-atlas-") as temporary:
        temporary_dir = Path(temporary)
        for builder, source_stem, numbered_stem in ALIASES:
            builder(temporary_dir, args.preview_dir)
            shutil.copyfile(
                temporary_dir / f"{source_stem}.svg",
                args.out_dir / f"{numbered_stem}.svg",
            )

    print(f"Generated {len(NEW_BUILDERS) + len(ALIASES)} numbered architecture SVGs in {args.out_dir}")


if __name__ == "__main__":
    main()
