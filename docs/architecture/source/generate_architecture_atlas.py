#!/usr/bin/env python3
"""Generate source-grounded architecture diagrams for HSA-UQ."""

from __future__ import annotations

import argparse
import textwrap
import xml.etree.ElementTree as ET
from pathlib import Path

import matplotlib

matplotlib.use("Agg")

import matplotlib.pyplot as plt
from matplotlib.patches import FancyArrowPatch, FancyBboxPatch, RegularPolygon


ROOT = Path(__file__).resolve().parents[3]
DEFAULT_OUTPUT = ROOT / "docs" / "assets" / "architecture"

from diagram_tooling.theme import (  # noqa: E402
    AMBER,
    BLUE,
    GRID,
    INK,
    NODE_STYLES,
    PALETTE,
    PAPER,
    RED,
    SLATE,
    TEAL,
    WHITE,
)

NODE_COLORS = {
    "app": (BLUE, NODE_STYLES["app"]["fill"]),
    "domain": (TEAL, NODE_STYLES["domain"]["fill"]),
    "external": (AMBER, NODE_STYLES["external"]["fill"]),
    "file": (SLATE, NODE_STYLES["file"]["fill"]),
    "warning": (RED, NODE_STYLES["warning"]["fill"]),
    "neutral": (SLATE, WHITE),
}


# The measured layout engine lives in ``diagram_engine.py``.  Importing it
# here keeps the historical builder function names and evidence comments while
# guaranteeing that every generated label is measured before placement.
from diagram_engine import (  # noqa: E402
    AMBER,
    BLUE,
    Diagram,
    GRID,
    INK,
    PAPER,
    SLATE,
    TEAL,
    WHITE,
    add_svg_accessibility,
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


def build_system_context(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "system-context",
        "HSA-UQ system context",
        "C4 context view | People, systems and engineering data around HSA-UQ",
        "Evidence: CMakeLists.txt, src/gui/pages.cpp, src/cli/main.cpp, fea/pipeline.py. "
        "FEA solvers are external; fatigue assessment is performed by HSA-UQ.",
    )
    diagram.box(3, 29, 17, 12, "Research engineer", "Chooses inputs, methods and weld model.", "neutral")
    diagram.group(26, 13, 51, 40, "HSA-UQ software system", BLUE)
    diagram.box(30, 34, 20, 12, "Desktop application", "Qt 6 UI, workflow, reports, FEA orchestration.", "app")
    diagram.box(54, 34, 19, 12, "Command-line app", "Run, validate, verify and FEA commands.", "app")
    diagram.box(30, 18, 20, 11, "Python FEA workflow", "Solver stresses; synthetic load history.", "app")
    diagram.box(54, 18, 19, 11, "hsa_core", "C++20 assessment engine shared by GUI and CLI.", "domain")
    diagram.box(80, 35, 17, 11, "FEA toolchain", "External Gmsh mesher + CalculiX solver.", "external")
    diagram.box(3, 8, 17, 11, "Local engineering files", "JSON config, stress CSV, decks, outputs.", "file")
    diagram.box(80, 7, 17, 10, "Assessment outputs", "Results JSON/CSV, audit, offline HTML.", "file")
    diagram.edge((20, 36), (26, 36), "uses", "message")
    diagram.edge((50, 39), (54, 25), "", "association")
    diagram.edge((63, 34), (63, 29), "", "dependency")
    diagram.edge((77, 32), (80, 40), "FEA tools", "message", (-3.0, 1.3))
    diagram.edge((40, 34), (40, 29), "QProcess", "message", (4, 0))
    diagram.edge((20, 13), (26, 16), "input files", "message", (0, 1.3))
    diagram.edge((77, 13), (80, 12), "reports", "message", (0, 1.3))
    diagram.save(output_dir, preview_dir)


def build_container_view(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "application-containers",
        "Applications and process boundaries",
        "C4 container view | Build targets and runtime processes",
        "hsa_core is one static-library target with internal source areas, not separate "
        "runtime services. Solid links are in-process dependencies; dashed arrows cross process boundaries.",
    )
    diagram.group(3, 16, 59, 38, "HSA-UQ C++ build targets", BLUE)
    diagram.box(5, 37, 24, 12, "hsa-uq-desktop process", "Qt Widgets; ProjectModel; FEAPage.", "app")
    diagram.box(5, 19, 24, 12, "hsa-uq-cli process", "CLI11 commands; file-based assessment entry point.", "app")
    diagram.box(34, 23, 26, 12, "hsa_core static library", "Domain, application, infrastructure, reporting.", "domain")
    diagram.box(64, 37, 18, 12, "Python FEA process", "Mesh, solve, postprocess; calls fatigue CLI.", "external")
    diagram.box(84, 37, 13, 12, "Gmsh", "2D quadrilateral mesh.", "external")
    diagram.box(84, 20, 13, 12, "CalculiX", "C3D20R solution.", "external")
    diagram.box(63, 18, 19, 13, "Local files", "JSON/CSV, .inp/.frd, results and audit.", "file")
    diagram.edge((29, 40), (34, 31), "links", "dependency", (0, 1.2))
    diagram.edge((29, 25), (34, 27), "links", "dependency", (0, 1.2))
    diagram.edge((29, 43), (64, 43), "QProcess starts Python -u", "message", (0, 1.6))
    diagram.edge((82, 43), (84, 43), "launches", "message", (0, 8.0))
    diagram.edge((82, 39), (84, 27), "launches", "message", (0, 1))
    diagram.edge((73, 37), (73, 31), "reads / writes", "message", (4, 0))
    diagram.edge((29, 21), (31, 11), "", "association")
    diagram.edge((31, 11), (72, 11), "writes reports", "association", (0, -1.3))
    diagram.edge((72, 11), (72, 18), "", "message")
    diagram.save(output_dir, preview_dir)


def build_dependency_layers(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "dependency-layers",
        "Compile-time dependency layers",
        "Static C++ organization | Source areas are grouped inside the hsa_core target",
        "Arrow direction means “depends on.” CMake confirms both front ends link hsa_core; "
        "internal layer boundaries are source/include dependencies, not separate CMake libraries.",
    )
    diagram.group(26, 8, 67, 46, "hsa_core (single static library)", BLUE)
    diagram.box(3, 39, 20, 11, "Presentation", "Desktop UI + CLI entry points; both link hsa_core.", "app")
    diagram.box(58, 40, 25, 10, "Application", "Use-case orchestration and repositories.", "app")
    diagram.box(58, 24, 25, 10, "Infrastructure", "JSON/CSV, hashes, serialization, audit.", "file")
    diagram.box(29, 24, 23, 10, "Domain", "Stress, fatigue, robustness and mesh math.", "domain")
    diagram.box(29, 11, 23, 9, "Reporting", "Offline HTML report generation.", "file")
    diagram.edge((23, 44), (58, 45), "uses", "dependency")
    diagram.edge((69, 40), (69, 34), "uses input / persistence ports", "dependency", (5, 0))
    diagram.edge((58, 43), (52, 29), "uses", "dependency", (-1, 0))
    diagram.edge((41, 20), (41, 24), "uses result types", "dependency", (5, 0))
    diagram.edge((52, 14), (58, 25), "uses serialization / audit", "dependency", (4, 0))
    diagram.save(output_dir, preview_dir)


def build_domain_map(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "domain-subsystems",
        "Domain calculation subsystem",
        "C++ domain flow | Sequence is the implemented numerical pipeline",
        "Source: include/hsa/pipeline.hpp and src/domain/pipeline.cpp. The plot is derived from "
        "the corrected hot-spot history; robustness reruns the pipeline at configured distances.",
    )
    diagram.box(3, 36, 18, 12.5, "StressDataset", "Time samples; reference-point columns.", "file")
    diagram.box(25, 36, 19, 12.5, "ExtrapolationStrategy", "Linear/quadratic weights at x/t ratios.", "domain")
    diagram.box(48, 36, 18, 12.5, "ThicknessCorrection", "One factor on the extrapolated history.", "domain")
    diagram.box(70, 36, 18, 12.5, "RainflowCounter", "Four-point counting -> CycleHistogram.", "domain")
    diagram.box(70, 17, 18, 12, "MinerDamageCalculator", "S-N life per bin -> DamageResult.", "domain")
    diagram.box(48, 17, 18, 12, "SNCurve", "Primary/secondary VA branches; cut-off.", "domain")
    diagram.box(25, 17, 19, 12, "RobustnessStudy", "Reruns pipeline over distance samples.", "domain")
    diagram.box(3, 17, 18, 12, "MeshStudyAnalyzer", "Compares levels; gates GCI analysis.", "domain")
    diagram.edge((21, 41), (25, 41), "samples", "association")
    diagram.edge((44, 41), (48, 41), "raw", "association")
    diagram.edge((66, 41), (70, 41), "history", "association")
    diagram.edge((79, 36), (79, 28), "CycleHistogram", "association")
    diagram.edge((66, 22), (70, 22), "S-N life", "association")
    diagram.edge((44, 22), (48, 22), "reruns", "dependency")
    diagram.edge((34, 36), (34, 28), "runs N times", "dependency")
    diagram.edge((12, 17), (12, 10), "independent analysis", "dependency")
    diagram.box(3, 2, 18, 12, "Mesh levels", "DataOrigin + solver\nprovenance.", "file")
    diagram.box(70, 2, 18, 12, "AssessmentResult", "PipelineResult + robustness\nsummaries.", "app")
    diagram.edge((79, 17), (79, 13), "DamageResult", "association")
    diagram.save(output_dir, preview_dir)


def build_assessment_components(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "assessment-components",
        "Assessment application components",
        "Application services and their data ports",
        "Source: include/hsa/repositories.hpp, src/application/repositories.cpp, "
        "src/application/assessment_service.cpp. Report generation is a caller responsibility.",
    )
    diagram.box(3, 39, 19, 12, "ConfigurationRepository", "Load JSON; resolve config path.", "file")
    diagram.box(3, 20, 19, 12, "DatasetRepository", "CSV -> StressDataset; SHA-256.", "file")
    diagram.box(28, 39, 20, 12, "executeAssessmentFile", "Loads config + dataset; hashes both.", "app")
    diagram.box(54, 39, 20, 12, "AssessmentService", "Validate; run methods + robustness.", "app")
    diagram.box(79, 39, 18, 12, "AssessmentResult", "Methods, provenance, hashes, warnings.", "domain")
    diagram.box(54, 19, 20, 12, "ProjectModel", "GUI draft -> AssessmentService.", "app")
    diagram.box(79, 19, 18, 12, "ReportGenerator", "HTML, JSON/CSV, audit records.", "file")
    diagram.box(28, 7, 20, 8, "CLI run", "Entry -> optional report.", "app")
    diagram.edge((28, 45), (22, 45), "loads config", "dependency")
    diagram.edge((28, 42), (22, 26), "loads CSV", "dependency", (0, -1))
    diagram.edge((48, 45), (54, 45), "calls", "dependency")
    diagram.edge((74, 45), (79, 45), "returns", "association")
    diagram.edge((54, 31), (54, 39), "calls service", "dependency", (5, 0))
    diagram.edge((74, 26), (79, 26), "request", "message")
    diagram.edge((88, 39), (88, 31), "result + dataset", "association", (5, 0))
    diagram.edge((38, 15), (38, 39), "entry point", "dependency", (-4, 0))
    diagram.save(output_dir, preview_dir)


def build_input_validation_sequence(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "input-validation-sequence",
        "Input loading and validation sequence",
        "Configuration JSON and stress CSV are independently parsed before assessment",
        "Errors are returned through Result<T, Error>; invalid inputs do not become success-shaped defaults.",
    )
    participants = [
        (3, "CLI / GUI"),
        (23, "Configuration\nRepository"),
        (43, "JSON\nparser"),
        (63, "Dataset\nRepository"),
        (83, "CSV parser +\nStressDataset"),
    ]
    for x, label in participants:
        diagram.box(x, 43, 14, 9, label, "", "app")
        diagram.axes.plot([x + 7, x + 7], [7, 43], color=GRID, linestyle="--", linewidth=1)
    messages = [
        (10, 30, "load config path"),
        (30, 50, "read + parse JSON"),
        (50, 30, "validated configuration"),
        (10, 70, "load referenced CSV"),
        (70, 90, "read, map, parse values"),
        (90, 70, "StressDataset or Error"),
        (70, 10, "validated dataset + SHA-256"),
        (30, 10, "configuration + hash"),
    ]
    y = 37
    for start_x, end_x, label in messages:
        diagram.edge((start_x, y), (end_x, y), label, "message", (0, 1.2))
        y -= 2.4
    diagram.box(18, 7, 57, 8, "Checks", "Schema/version; required fields; finite values;\nstrictly increasing time; domain validation.", "warning")
    diagram.save(output_dir, preview_dir)


def build_cli_sequence(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "cli-assessment-sequence",
        "CLI assessment and report sequence",
        "The assessment service returns results; the CLI then optionally generates report artifacts",
        "With --no-report (used by the FEA bridge), execution stops after the assessment summary.",
    )
    participants = [
        (3, "hsa-uq-cli"),
        (22, "executeAssessment\nFile"),
        (42, "Repositories"),
        (62, "AssessmentService"),
        (82, "ReportGenerator"),
    ]
    for x, label in participants:
        diagram.box(x, 43, 15, 9, label, "", "app")
        diagram.axes.plot([x + 7.5, x + 7.5], [7, 43], color=GRID, linestyle="--", linewidth=1)
    messages = [
        (10.5, 29.5, "run config.json"),
        (29.5, 49.5, "load JSON, CSV, hashes"),
        (49.5, 69.5, "run(config, dataset)"),
        (69.5, 49.5, "AssessmentResult"),
        (49.5, 29.5, "ExecutedAssessment"),
        (29.5, 10.5, "return result + dataset"),
        (10.5, 89.5, "unless --no-report"),
        (89.5, 10.5, "HTML / JSON / CSV / audit"),
    ]
    y = 37
    for start_x, end_x, label in messages:
        diagram.edge((start_x, y), (end_x, y), label, "message", (0, 1.2))
        y -= 2.4
    diagram.box(22, 7, 54, 8, "Report artifacts", "HTML, results/configuration JSON, histories,\ncycle/damage CSV, audit records.", "file")
    diagram.save(output_dir, preview_dir)


def build_gui_assessment_sequence(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "gui-assessment-sequence",
        "Desktop assessment execution",
        "In-process assessment path | The normal Run Assessment action is synchronous",
        "Source: RunAssessmentPage::runAssessment and ProjectModel::run. Do not confuse this path "
        "with the separate asynchronous QProcess FEA workflow.",
    )
    participants = [
        (2, "Researcher"),
        (22, "RunAssessment\nPage"),
        (42, "ProjectModel"),
        (62, "AssessmentService"),
        (82, "Results page"),
    ]
    for x, label in participants:
        diagram.box(x, 43, 13, 9, label, "", "app")
        diagram.axes.plot([x + 6.5, x + 6.5], [7, 43], color=GRID, linestyle="--", linewidth=1)
    messages = [
        (8.5, 28.5, "click Run"),
        (28.5, 48.5, "run() on UI thread"),
        (48.5, 68.5, "service.run(...)"),
        (68.5, 48.5, "AssessmentResult"),
        (48.5, 28.5, "store result"),
        (28.5, 88.5, "navigate on success"),
        (88.5, 28.5, "read result from model"),
    ]
    y = 37
    for start_x, end_x, label in messages:
        diagram.edge((start_x, y), (end_x, y), label, "message", (0, 1.2))
        y -= 2.7
    diagram.box(25, 7, 62, 8, "Execution note", "Assessment is synchronous in ProjectModel::run;\nonly refined FEA uses QProcess.", "warning")
    diagram.save(output_dir, preview_dir)


def build_fea_sequence(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "fea-process-sequence",
        "Asynchronous refined FEA-to-fatigue workflow",
        "GUI QProcess owns the external workflow process and streams both output channels",
        "FEAPage starts Python with -u and PYTHONUNBUFFERED=1; QProcess::finished updates status. "
        "The UI event loop remains available while the external workflow runs.",
    )
    participants = [
        (2, "Researcher"),
        (18, "FEAPage"),
        (34, "QProcess"),
        (50, "fea/pipeline.py"),
        (66, "Gmsh +\nCalculiX"),
        (82, "CLI / Assessment\nService"),
    ]
    for x, label in participants:
        diagram.box(x, 43, 14, 9, label, "", "app")
        diagram.axes.plot([x + 7, x + 7], [7, 43], color=GRID, linestyle="--", linewidth=1)
    messages = [
        (9, 25, "Run refined case"),
        (25, 41, "start Python -u"),
        (41, 57, "spawn FEA pipeline"),
        (57, 73, "mesh + solve"),
        (73, 57, ".frd + exit status"),
        (57, 89, "CSV/config; CLI --no-report"),
        (89, 57, "AssessmentResult"),
        (41, 25, "readyRead stdout/stderr"),
        (25, 9, "live log + completion"),
    ]
    y = 39
    for start_x, end_x, label in messages:
        diagram.edge((start_x, y), (end_x, y), label, "message", (0, 1.2))
        y -= 2.3
    diagram.box(18, 5, 68, 9, "Process output", "Gmsh -> C3D20R deck -> CalculiX -> stress recovery\n-> synthetic history -> fatigue assessment.", "file")
    diagram.save(output_dir, preview_dir)


def build_data_lineage(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "data-lineage",
        "Assessment and FEA data lineage",
        "Two input routes converge on the same C++ fatigue assessment",
        "The bundled dataset is synthetic. Refined FEA stress fields are solver-derived, but the "
        "570-sample fatigue load history is a synthetic proportional scaling of one static solution.",
    )
    diagram.box(3, 42, 20, 11, "Bundled/demo route", "Synthetic CSV + versioned assessment JSON.", "file")
    diagram.box(3, 22, 20, 11, "Refined FEA route", "Gmsh -> CalculiX .frd -> reference stresses.", "external")
    diagram.box(29, 22, 22, 11, "Generated assessment inputs", "570-sample CSV + generated config JSON.", "warning")
    diagram.box(58, 32, 18, 12, "HSA-UQ core", "Validate, extrapolate, count, assess damage.", "domain")
    diagram.box(81, 32, 17, 12, "Evidence outputs", "JSON/CSV, checksums, audit, HTML report.", "file")
    diagram.edge((23, 47), (58, 39), "JSON + CSV", "message", (0, 1))
    diagram.edge((23, 27), (29, 27), "", "message")
    diagram.edge((51, 28), (58, 35), "", "message")
    diagram.edge((76, 38), (81, 38), "", "dependency")
    diagram.box(25, 7, 55, 8, "Evidence labels", "Demo: synthetic. FEA: solver-derived static stress\nplus synthetic loading. Neither is fatigue validation.", "warning")
    diagram.save(output_dir, preview_dir)


def build_assessment_object_model(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "assessment-object-model",
        "Assessment result object model",
        "UML class view | Results retain configuration, method pipelines and robustness evidence",
        "Solid diamonds indicate by-value or vector ownership. Evidence: include/hsa/assessment.hpp, "
        "configuration.hpp, pipeline.hpp and robustness.hpp.",
    )
    diagram.class_box(
        34,
        45,
        32,
        18,
        "AssessmentConfiguration",
        [
            "ProvenanceInfo",
            "GeometryInfo + MaterialInfo",
            "StressHistorySpec + ExtrapolationSpec",
            "SNParameters + ThicknessSpec",
            "RobustnessSpec",
        ],
        ["validateConfiguration(columns)"],
    )
    diagram.class_box(
        34,
        21,
        32,
        19,
        "AssessmentResult",
        [
            "configuration",
            "vector<MethodAssessment>",
            "vector<RobustnessResult>",
            "input SHA-256 + sample_count",
            "warnings + build metadata",
        ],
        ["primary()", "comparison()"],
    )
    diagram.class_box(
        3,
        24,
        26,
        15,
        "MethodAssessment",
        ["method: string", "pipeline: PipelineResult"],
        [],
    )
    diagram.class_box(
        3,
        5,
        26,
        14,
        "PipelineResult",
        ["hot-spot histories + weights", "CycleHistogram", "DamageResult"],
        [],
    )
    diagram.class_box(
        71,
        24,
        26,
        15,
        "RobustnessResult",
        ["intervals + sample summaries", "stress / damage bounds", "containment flags + warnings"],
        ["run(...)"],
    )
    diagram.edge((50, 40), (50, 45), "1", "composition", (3, 0))
    diagram.edge((34, 30), (29, 30), "0..*", "composition", (0, 1.3))
    diagram.edge((66, 30), (71, 30), "0..*", "composition", (0, 1.3))
    diagram.edge((16, 24), (16, 19), "1", "composition", (3, 0))
    diagram.save(output_dir, preview_dir)


def build_fatigue_domain_model(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "fatigue-domain-class-model",
        "Fatigue-domain class relationships",
        "UML class view | Strategy inheritance and cycle-to-damage collaborators",
        "The pipeline sequence is shown separately in domain-subsystems.svg. UML inheritance uses "
        "open triangles; dependencies are dashed arrows.",
    )
    diagram.class_box(
        34,
        43,
        28,
        16,
        "ExtrapolationStrategy",
        ["id() + nominalRatios()", "computeWeights(ratios)", "extrapolate(points)"],
        [],
        stereotype="abstract",
    )
    diagram.class_box(
        3,
        19,
        24,
        14,
        "LinearExtrapolation",
        ["nominal ratios: 0.4, 1.0"],
        ["computeWeights(...)"],
    )
    diagram.class_box(
        34,
        19,
        28,
        14,
        "QuadraticExtrapolation",
        ["nominal ratios: 0.4, 0.9, 1.4"],
        ["computeWeights(...)"],
    )
    diagram.class_box(
        3,
        43,
        24,
        16,
        "StressDataset",
        ["time + stress columns", "provenance label"],
        ["sampleAtRatio(ratio)"],
    )
    diagram.class_box(
        68,
        43,
        29,
        16,
        "RainflowCounter",
        ["RainflowConvention"],
        ["countSamples(...)", "countReversals(...)"],
    )
    diagram.class_box(
        68,
        20,
        29,
        14,
        "CycleHistogram",
        ["bins + cycle records", "total cycles + reversals"],
        [],
    )
    diagram.class_box(
        34,
        2,
        28,
        14,
        "SNCurve",
        ["SNParameters; C1, C2", "knee / cut-off stresses"],
        ["evaluate(range) -> SNLife"],
    )
    diagram.class_box(
        68,
        2,
        29,
        14,
        "MinerDamageCalculator",
        ["no persistent state"],
        ["compute(histogram, curve)", "-> DamageResult"],
    )
    diagram.edge((15, 33), (40, 43), "", "inheritance")
    diagram.edge((48, 33), (48, 43), "", "inheritance")
    diagram.edge((82, 43), (82, 34), "returns", "dependency", (4, 0))
    diagram.edge((82, 16), (82, 20), "consumes", "dependency", (4, 0))
    diagram.edge((68, 9), (62, 9), "uses S-N life", "dependency", (0, 1.3))
    diagram.save(output_dir, preview_dir)


def build_fea_ui_model(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "fea-ui-class-model",
        "FEA GUI and mesh-viewer class relationships",
        "UML class view | The refined workflow is QProcess-based; the mesh viewer is a custom Qt widget",
        "FEAPage uses FEAExecutionService for solver availability; the separate C++ service also "
        "contains a synchronous solver path. MeshViewport is private to mesh_viewer.cpp.",
    )
    diagram.class_box(3, 47, 22, 13, "QWidget", [], [])
    diagram.class_box(
        31,
        47,
        25,
        13,
        "PageWidget",
        ["ProjectModel* model_"],
        ["refresh()", "navigateRequested"],
    )
    diagram.class_box(
        31,
        24,
        25,
        16,
        "FEAPage",
        ["QProcess* workflowProcess_", "lastMeshPath_"],
        ["runRefinedWorkflow()", "openMeshViewer()"],
    )
    diagram.class_box(
        64,
        47,
        27,
        13,
        "QProcess",
        ["separate stdout / stderr"],
        ["readyRead*", "finished / errorOccurred"],
    )
    diagram.class_box(
        64,
        25,
        27,
        14,
        "Python FEA process",
        ["pipeline.py refined"],
        ["Gmsh -> CalculiX -> fatigue CLI"],
    )
    diagram.class_box(
        3,
        25,
        24,
        14,
        "MeshViewerDialog",
        [".inp mesh deck"],
        ["exec()"],
    )
    diagram.class_box(
        3,
        5,
        24,
        12,
        "MeshViewport",
        ["private Qt QWidget"],
        ["load + draw wireframe"],
    )
    diagram.class_box(
        64,
        5,
        27,
        13,
        "FEAExecutionService",
        ["solver / mesher paths"],
        ["availability probe", "runTwelveRunExperiment(...)"],
    )
    diagram.edge((31, 53), (25, 53), "", "inheritance")
    diagram.edge((43, 40), (43, 47), "", "inheritance")
    diagram.edge((56, 32), (64, 52), "", "composition")
    diagram.edge((77, 47), (77, 39), "starts process", "message", (5, 0))
    diagram.edge((31, 32), (27, 32), "opens .inp", "dependency", (0, 1.3))
    diagram.edge((15, 25), (15, 17), "contains", "composition", (4, 0))
    diagram.edge((56, 26), (64, 16), "checks availability", "dependency", (0, 1.3))
    diagram.save(output_dir, preview_dir)


def build_reporting_audit_flow(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "reporting-audit-flow",
        "Report generation and audit outputs",
        "Reporting boundary | Deterministic calculations and volatile timestamps are separated",
        "ReportGenerator writes HTML, configuration/results JSON, history and damage CSVs; "
        "AuditLogger writes deterministic and timestamped volatile records.",
    )
    diagram.box(3, 38, 19, 13, "AssessmentResult", "Configuration, values, hashes, provenance.", "domain")
    diagram.box(28, 38, 21, 13, "ReportGenerator", "Offline HTML + artifact writers.", "app")
    diagram.box(55, 38, 20, 13, "Serialization", "JSON; cycle/damage CSV; hot-spot history CSV.", "file")
    diagram.box(55, 17, 20, 13, "AuditLogger", "Deterministic + timestamped volatile records.", "file")
    diagram.box(80, 39, 17, 12, "HTML report", "Offline report.html + Plotly license.", "file")
    diagram.box(80, 21, 17, 11, "Analysis CSVs", "History, cycle histogram and damage per bin.", "file")
    diagram.box(80, 5, 17, 11, "Audit JSON", "audit_deterministic.json; audit_volatile.json.", "file")
    diagram.edge((22, 44), (28, 44), "result + dataset", "association", (0, -10.0))
    diagram.edge((49, 45), (55, 45), "writes", "dependency")
    diagram.edge((49, 42), (55, 24), "writes audit", "dependency", (0, -1))
    diagram.edge((38, 51), (38, 55), "", "association")
    diagram.edge((38, 55), (88, 55), "renders", "association", (0, 1.3))
    diagram.edge((88, 55), (88, 51), "", "dependency")
    diagram.edge((75, 43), (80, 28), "JSON / CSV", "dependency", (0, -1))
    diagram.edge((75, 21), (80, 11), "two records", "dependency", (0, -1))
    diagram.save(output_dir, preview_dir)


def build_result_error_contract(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "result-error-contract",
        "Result and error propagation contract",
        "C++ API contract | Operations return either a value or a structured Error",
        "Result<T> stores variant<T, Error>; callers test hasValue() / operator bool before access. "
        "The API does not silently substitute success values for invalid input.",
    )
    diagram.box(4, 38, 21, 13, "Producer", "Parser, repository, numerical operation.", "app")
    diagram.box(34, 38, 27, 13, "Result<T>", "variant<T, Error>; hasValue(); value(); error().", "domain")
    diagram.box(70, 38, 26, 13, "Error", "ErrorCode + message + context.", "warning")
    diagram.box(34, 17, 27, 13, "Caller", "Checks result; propagates or reports the error.", "app")
    diagram.box(4, 17, 21, 13, "Result<void>", "Optional Error for void operations.", "domain")
    diagram.box(70, 17, 26, 13, "Error categories", "Schema, input, numerical, internal.", "warning")
    diagram.edge((25, 44), (34, 44), "returns", "association")
    diagram.edge((61, 47), (70, 47), "failure branch", "association")
    diagram.edge((47, 38), (47, 30), "success / failure check", "dependency", (5, 0))
    diagram.edge((61, 23), (70, 23), "typed by", "association")
    diagram.edge((34, 20), (25, 20), "same contract", "association")
    diagram.save(output_dir, preview_dir)


def build_fea_process_state(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "fea-process-state",
        "Refined FEA process state transitions",
        "GUI QProcess lifecycle | Output events update the log without blocking the event loop",
        "The C++ FEARun status enum (Pending / Running / Completed / Failed / Skipped) belongs "
        "to the separate FEA study model, not to QProcess itself.",
    )
    diagram.box(4, 30, 18, 12, "Ready", "QProcess::NotRunning\nRun button enabled.", "neutral")
    diagram.box(33, 30, 20, 12, "Running", "Progress indeterminate.\nreadyRead appends both streams.", "app")
    diagram.box(70, 42, 24, 12, "Completed", "Normal exit + exit code 0.\nSummary and mesh action update.", "domain")
    diagram.box(70, 17, 24, 12, "Failed", "Start error, crash or nonzero exit.\nFailure is shown in log/status.", "warning")
    diagram.edge((22, 36), (33, 36), "start()", "message")
    diagram.edge((53, 38), (70, 47), "finished: success", "message", (0, 1.3))
    diagram.edge((53, 33), (70, 23), "error / failed exit", "message", (0, -1))
    diagram.box(33, 8, 35, 9, "Independent state model", "FEARun.status is a separate domain enum.", "file")
    diagram.save(output_dir, preview_dir)


def build_quality_test_map(output_dir: Path, preview_dir: Path | None) -> None:
    diagram = Diagram(
        "quality-test-map",
        "Build, test and numerical QA map",
        "CTest entry points declared by CMakeLists.txt",
        "Run the configured suite with ctest --test-dir build --output-on-failure. Test availability "
        "depends on the enabled CMake options and built targets.",
    )
    diagram.box(3, 40, 20, 12, "CTest", "Single test discovery and execution interface.", "app")
    diagram.box(30, 42, 23, 12, "Unit tests", "hsa-uq-unit-tests -> hsa-uq-tests.", "domain")
    diagram.box(30, 25, 23, 12, "UI acceptance", "hsa-uq-ui-acceptance -> desktop --ui-self-test.", "app")
    diagram.box(60, 42, 18, 12, "QA runner", "Smoke + full QA profiles.", "file")
    diagram.box(82, 42, 16, 12, "Combinatorial", "Config-space tests.", "file")
    diagram.box(60, 24, 18, 12, "Fault injection", "hsa-qa-fault.", "warning")
    diagram.box(82, 24, 16, 12, "Performance", "hsa-qa-performance.", "file")
    diagram.box(60, 6, 18, 12, "Soak", "hsa-qa-soak.", "file")
    diagram.group(27, 4, 72, 55, "Independent registered CTest entries", BLUE)
    diagram.edge((23, 46), (27, 46), "runs", "dependency")
    diagram.save(output_dir, preview_dir)


def main() -> None:
    args = parse_args()
    plt.rcParams.update(
        {
            "font.family": "DejaVu Sans",
            "font.size": 9,
            "svg.fonttype": "none",
            "svg.hashsalt": "hsa-uq-architecture-atlas",
        }
    )
    builders = (
        build_system_context,
        build_container_view,
        build_dependency_layers,
        build_domain_map,
        build_assessment_components,
        build_input_validation_sequence,
        build_cli_sequence,
        build_gui_assessment_sequence,
        build_fea_sequence,
        build_data_lineage,
        build_assessment_object_model,
        build_fatigue_domain_model,
        build_fea_ui_model,
        build_reporting_audit_flow,
        build_result_error_contract,
        build_fea_process_state,
        build_quality_test_map,
    )
    for builder in builders:
        builder(args.out_dir, args.preview_dir)
    print(f"Generated {len(builders)} architecture SVGs in {args.out_dir}")


if __name__ == "__main__":
    main()
