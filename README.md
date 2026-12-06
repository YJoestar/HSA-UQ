# HSA-UQ

<div align="center">

<img src="docs/assets/illustrations/project-hero.svg" alt="HSA-UQ: Hot-Spot Analysis and Deterministic Sensitivity Quantification for welded structures" width="900">

**Numerical sensitivity and uncertainty quantification for welded-structure hot-spot fatigue assessment**

[![CI](https://img.shields.io/github/actions/workflow/status/YJoestar/HSA-UQ/ci.yml?branch=main&style=flat-square&logo=github)](https://github.com/YJoestar/HSA-UQ/actions/workflows/ci.yml)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-1E567A?style=flat-square&logo=cplusplus&logoColor=white)](CMakeLists.txt)
[![Qt 6](https://img.shields.io/badge/Qt-6-0F766E?style=flat-square&logo=qt&logoColor=white)](CMakeLists.txt)
[![CMake](https://img.shields.io/badge/CMake-3.21%2B-475569?style=flat-square&logo=cmake&logoColor=white)](CMakePresets.json)
[![Tests](https://img.shields.io/badge/Unit%20Tests-52%2F52%20passing-0F766E?style=flat-square)](tests/unit)
[![License: MIT](https://img.shields.io/badge/License-MIT-475569?style=flat-square)](LICENSE)

[Overview](#overview) · [Quick start](#quick-start) · [Scientific method](#scientific-method) · [Architecture](#architecture) · [Evidence &amp; status](#evidence-and-status) · [Documentation](#documentation) · [Citation](#citation)

</div>

> [!IMPORTANT]
> **HSA-UQ is a numerical post-processing and assessment framework, not a general-purpose finite-element solver.**
> Gmsh and CalculiX (`ccx_i8`) are external tools orchestrated only by the refined FEA workflow. Bundled demonstration datasets are **synthetic** and exist to verify software behavior — they are not experimental fatigue evidence.

---

## Overview

**HSA-UQ** implements a traceable, source-grounded C++20 pipeline for welded-structure hot-spot fatigue assessment. It ingests sampled reference-point stress histories, applies exact IIW extrapolation and thickness scaling, counts cycles via a documented four-point rainflow convention, evaluates variable-amplitude S-N curves, and emits SHA-256-tracked JSON, CSV, and standalone offline HTML reports.

- **Exact rational IIW weights** — Linear ($5/3,\,-2/3$) and quadratic ($63/25,\,-56/25,\,18/25$) extrapolation evaluated at every time sample before cycle counting.
- **Qt-independent `hsa_core`** — Single C++20 static library shared by both the Qt 6 desktop application and the CLI11 tool.
- **Auditable provenance** — Records input/configuration SHA-256 hashes plus separate deterministic and volatile audit logs.
- **Offline scientific reports** — Generates self-contained HTML reports with vendored Plotly.js (zero CDN dependency).

<div align="center">
  <img src="docs/assets/readme/assessment-pipeline.svg" alt="HSA-UQ seven-stage assessment pipeline: Validate, Extrapolate, Thickness, Rainflow, Evaluate S-N, Accumulate, and Report" width="920">
</div>

| Stage | Operation | Source | Output |
|---|---|---|---|
| **1 · Validate** | Check JSON schema v1.0 & monotonic finite CSV; hash both files | `src/infrastructure/` | Validated config + SHA-256 |
| **2 · Extrapolate** | Apply IIW linear or quadratic weights at every time sample | `src/domain/extrapolation.cpp` | Uncorrected hot-spot history |
| **3 · Thickness** | Scale by $(t_{\mathrm{ref}}/t)^{n_t}$ when $t > t_{\mathrm{ref}}$ | `src/domain/thickness.cpp` | Corrected hot-spot history |
| **4 · Rainflow** | `thesis_four_point` counting (full $= 1.0$, residual $= 0.5$) | `src/domain/rainflow.cpp` | Cycle histogram |
| **5 · Evaluate S-N** | Evaluate configured IIW FAT primary ($m_1$) and VA ($m_2$) branches | `src/domain/sn_curve.cpp` | Cycle lives $N_k$ per bin |
| **6 · Accumulate** | Palmgren–Miner $D = \sum n_k / N_k$ + deterministic position sweeps | `src/domain/damage.cpp` | Damage $D$ & sensitivity bounds |
| **7 · Report** | Write JSON/CSV results, audit records, and offline HTML | `src/reporting/` | Reproducible artifact bundle |

---

## Desktop & CLI capabilities

The desktop application and CLI share the exact same `AssessmentService` in `hsa_core`. Standard assessments execute synchronously in process; only the refined FEA path crosses process boundaries asynchronously via `QProcess`.

<div align="center">
  <img src="docs/assets/readme/desktop-preview.svg" alt="Illustrative SVG preview of the HSA-UQ Qt 6 desktop application populated with recorded synthetic demo CLI outputs" width="860">
</div>

<div align="center">
  <sub><em>Illustrative SVG interface preview populated with recorded synthetic demonstration CLI outputs (192.95 MPa linear range, D = 3.74 × 10⁻⁵). Not experimental fatigue evidence.</em></sub>
</div>

<br>

| Capability | Status | Implementation notes |
|---|---|---|
| IIW linear extrapolation | Implemented | Exact rational weights $5/3,\,-2/3$ at $0.4t,\,1.0t$ |
| IIW quadratic extrapolation | Implemented | Exact rational weights $63/25,\,-56/25,\,18/25$ at $0.4t,\,0.9t,\,1.4t$ |
| `thesis_four_point` rainflow | Implemented | Plateau compression, 4-point pairs ($1.0$), residual half-cycles ($0.5$) |
| IIW FAT S-N curves | Implemented | Primary slope $m_1$, VA slope $m_2$, knee $\Delta\sigma_D$, cut-off $\Delta\sigma_L$ |
| Thickness correction | Implemented | Identity at $t \le t_{\mathrm{ref}}$; $(t_{\mathrm{ref}}/t)^{n_t}$ for $t > t_{\mathrm{ref}}$ |
| Palmgren–Miner accumulation | Implemented | Per-bin $n_k/N_k$ contributions and $D \ge 1$ criticality flag |
| Reference-distance sensitivity | Implemented | Nominal, corner, and sampled sweeps with containment checks |
| Qt 6 desktop interface | Implemented | Light/dark themes, SVG icons, WCAG 2.2 AA contrast audited |
| Command-line interface | Implemented | `info`, `validate`, `verify`, `run`, `fea`, `--interactive` |
| Offline HTML reports | Implemented | Standalone HTML with vendored Plotly.js and audit metadata |
| Gmsh / CalculiX workflow | Partial | Two geometry variants completed; 12-run matrix incomplete |
| 3D mesh viewer | Partial | Rotatable Qt wireframe only; no stress-contour rendering |

---

## Quick start

### Prerequisites

- **Core + CLI (`core-only` preset):** CMake 3.21+, Ninja, a C++20 compiler (GCC/Clang/MSVC), GoogleTest, CLI11, `nlohmann/json`.
- **Full Desktop + CLI (`windows-release` preset):** Adds Qt 6 Widgets (`Charts` / `Svg`).
- **Refined FEA workflow (optional):** External Gmsh and CalculiX (`ccx_i8`) plus Python 3.11+.

### Build & run (Windows — MSYS2 UCRT64)

```powershell
git clone https://github.com/YJoestar/HSA-UQ.git
cd HSA-UQ

# Configure, build, and test full Desktop + CLI + GoogleTest suite
cmake --preset windows-release
cmake --build build/release --config Release --parallel
ctest --test-dir build/release --output-on-failure
```

For a lightweight **core-and-CLI** build without Qt:

```powershell
cmake --preset core-only
cmake --build build/core --config Release --parallel
ctest --test-dir build/core --output-on-failure
```

Launch the desktop application or explore the CLI:

```powershell
# Desktop GUI
.\build\release\bin\hsa-uq-desktop.exe

# CLI subcommands
.\build\release\bin\hsa-uq-cli.exe info
.\build\release\bin\hsa-uq-cli.exe validate examples\demo\assessment.json
.\build\release\bin\hsa-uq-cli.exe verify
.\build\release\bin\hsa-uq-cli.exe run examples\demo\assessment.json --out reports\demo
.\build\release\bin\hsa-uq-cli.exe fea status
.\build\release\bin\hsa-uq-cli.exe --interactive
```

<details>
<summary><strong>Windows one-click launchers &amp; recorded CLI output</strong></summary>

For Windows environments with MSYS2 UCRT64 configured, helper batch scripts are provided at the repository root:

- `Build-And-Run-HSA-UQ.cmd` — Configures, builds, and launches the desktop application.
- `Run-HSA-UQ.cmd` — Auto-selects the newest valid `hsa-uq-desktop.exe` (`build\release\bin` or `dist\HSA-UQ`).

Running `hsa-uq-cli.exe run examples\demo\assessment.json --out reports\demo` produces:

```text
Assessment: demo-comparison
  Dataset: D:\HCU CQ\datasets\synthetic\demo_stress_history.csv
  Samples: 601
  Primary method: linear_iiw
  Hot-spot range (uncorrected): 200.117 MPa
  Hot-spot range (corrected):   192.951 MPa
  Rainflow cycles: 48.5
  Miner damage D: 3.73912e-05
  Critical (D >= 1): no
```

</details>

---

## Scientific method

### Hot-spot stress extrapolation

Structural hot-spot stress at the weld toe ($x = 0$) is extrapolated from surface reference positions normalized by plate thickness $t$. The C++ domain layer preserves exact rational coefficients with no rounding during computation, evaluating the weighted combination at **every time sample** prior to thickness scaling and rainflow counting:

<div align="center">
  <img src="docs/assets/illustrations/welded-joint-concept.svg" alt="IIW type-a welded joint schematic showing plate thickness t, weld toe at x=0, and normalized reference positions 0.4t, 0.9t, 1.0t, 1.4t" width="860">
</div>

$$
\sigma_{\mathrm{hs}}(t_i)=\sum_{j=1}^{n_p}w_j(r_j)\,\sigma_j(t_i),
\qquad
\sum_{j=1}^{n_p}w_j = 1
$$

| Method | Reference positions | Exact rational weights |
|---|---|---|
| **Linear IIW type-a** | $0.4t,\,1.0t$ | $\dfrac{5}{3},\;-\dfrac{2}{3}$ |
| **Quadratic IIW type-a** | $0.4t,\,0.9t,\,1.4t$ | $\dfrac{63}{25},\;-\dfrac{56}{25},\;\dfrac{18}{25}$ |

<details>
<summary><strong>View conceptual linear vs. quadratic extrapolation curve</strong></summary>
<br>
<div align="center">
  <img src="docs/assets/illustrations/hotspot-extrapolation-concept.svg" alt="Conceptual comparison of linear and quadratic IIW hot-spot extrapolation to x/t = 0" width="860">
</div>
</details>

### Thickness scaling, rainflow counting & S-N fatigue

1. **Thickness correction:** When plate thickness exceeds the reference thickness ($t > t_{\mathrm{ref}}$), the extrapolated hot-spot stress history is scaled by $(t_{\mathrm{ref}} / t)^{n_t}$; for $t \le t_{\mathrm{ref}}$, the factor is exactly $1.0$.
2. **Rainflow counting (`thesis_four_point`):** Applies plateau compression, four-point comparisons with pair extraction (weight $1.0$), and residual half-cycle handling (weight $0.5$).
3. **S-N curve & Palmgren–Miner accumulation:** Evaluates primary slope $m_1$ above knee stress $\Delta\sigma_D$, secondary variable-amplitude slope $m_2$ between $\Delta\sigma_D$ and cut-off $\Delta\sigma_L$, and assigns zero damage below $\Delta\sigma_L$:

<div align="center">
  <img src="docs/assets/scientific/06-configured-sn-curve.svg" alt="Configured variable-amplitude IIW FAT-class S-N curve showing FAT 90 MPa, primary slope m1=3, secondary slope m2=5, knee stress 52.6 MPa, and cut-off stress 33.2 MPa" width="860">
</div>

$$
D=\sum_k\frac{n_k}{N_k},
\qquad
n_k=c_k w_k
$$

> [!NOTE]
> A result $D \ge 1$ is reported strictly as a conventional design criticality index, not a universal physical failure threshold. Reference-distance robustness outputs are deterministic sensitivity sweeps across position intervals, not probabilistic uncertainty bounds.

---

## Architecture

`hsa_core` is a Qt-independent static C++20 library containing all domain math, application orchestration, I/O infrastructure, and offline HTML reporting. Both `hsa-uq-desktop` and `hsa-uq-cli` link against it directly.

<div align="center">
  <img src="docs/assets/architecture/01-system-context.svg" alt="HSA-UQ C4 system context diagram showing desktop, CLI, hsa_core library, external Gmsh/CalculiX tools, and local inputs/outputs" width="900">
</div>

| Source directory | Responsibility |
|---|---|
| `src/domain/` | Extrapolation weights, thickness scaling, `thesis_four_point` rainflow, S-N curve, Miner damage, robustness & mesh-study math |
| `src/application/` | `AssessmentService`, `DemoRunner`, and repository interfaces |
| `src/infrastructure/` | JSON configuration loading, CSV parsing, SHA-256 hashing, deterministic/volatile audit logs, FEA process execution |
| `src/reporting/` | Standalone offline HTML report generator (vendored Plotly.js) |
| `src/cli/` | CLI11 command interface (`info`, `validate`, `verify`, `run`, `fea`) |
| `src/gui/` | Qt 6 Widgets pages, theme tokens, interactive plots, and 3D wireframe mesh viewer |

Standard assessments run synchronously inside the caller's process. Only the refined FEA workflow runs asynchronously via `QProcess`, invoking Python, Gmsh, CalculiX, and `hsa-uq-cli`:

<div align="center">
  <img src="docs/assets/architecture/17-runtime-sequences.svg" alt="Observed runtime execution lanes: CLI and Desktop run AssessmentService in-process; Refined FEA uses async QProcess across Python, Gmsh, CalculiX, and CLI" width="900">
</div>

Browse the full [Architecture Atlas](docs/architecture/README.md) for all 20 source-linked system, class, and data-lifecycle diagrams.

---

## Evidence and status

HSA-UQ strictly separates numerical verification, independent validation, synthetic demonstrations, and solver-derived artifacts:

| Evidence class | Meaning in this repository |
|---|---|
| **Verification** | Confirms implemented algorithms against analytical values and worked examples (`AV1–AV10`, `X1–X2`, 52 unit tests) |
| **Validation** | Reserved for independent experimental or benchmark fatigue comparison (not claimed here) |
| **Synthetic** | Deterministic multi-harmonic or proportional datasets exercising software pipelines |
| **Solver-derived** | Geometry variants executed locally with Gmsh 4.15.2 and CalculiX `ccx_i8` 2.23 |

### Verified status snapshot

- **Unit & verification suites:** 52/52 GoogleTest cases across 12 suites pass; CLI `verify` passes all 12 checks (`AV1–AV10`, `X1–X2`).
- **UI & accessibility:** 18/18 Qt light/dark UI acceptance checks and 96/96 WCAG contrast checks pass.
- **Throughput benchmark:** 1,000,000 samples processed in **0.730 s** (~1.37M samples/s, 17.3% faster than baseline; single recorded run per size).
- **Refined FEA workflow:** Exercised on two C3D20R geometry variants (14,190-element fillet and 13,380-element no-fillet). These two variants are **not** a mesh-convergence study, and their 570-sample histories use synthetic proportional scaling.

<div align="center">
  <img src="docs/assets/scientific/02-extrapolated-histories.svg" alt="Extrapolated hot-spot stress histories from the synthetic demonstration CSV: Linear IIW vs Quadratic IIW and their sample-by-sample residual" width="880">
</div>

<div align="center">
  <sub><em>Synthetic demonstration output from <code>datasets/synthetic/demo_stress_history.csv</code> (601 samples). Not solver-derived or experimental fatigue evidence.</em></sub>
</div>

<details>
<summary><strong>Explore additional verified plots &amp; demo metrics</strong></summary>

| Metric (synthetic demo) | Linear IIW (`0.4t, 1.0t`) | Quadratic IIW (`0.4t, 0.9t, 1.4t`) |
|---|---:|---:|
| Uncorrected hot-spot range | 200.117 MPa | 207.097 MPa |
| Corrected hot-spot range ($t=30\text{ mm},\,t_{\mathrm{ref}}=25\text{ mm}$) | 192.951 MPa | 199.682 MPa |
| Rainflow cycles (`thesis_four_point`) | 48.5 | 45.5 |
| Palmgren–Miner damage $D$ | $3.739 \times 10^{-5}$ | $4.086 \times 10^{-5}$ |

<div align="center">
  <img src="docs/assets/scientific/08-method-comparison.svg" alt="Comparison of uncorrected and corrected hot-spot stress range and Miner damage between linear and quadratic IIW methods" width="860">
  <br><br>
  <img src="docs/assets/scientific/05-reference-distance-sensitivity.svg" alt="Deterministic reference-distance sensitivity sweep showing hot-spot stress range versus Miner damage across perturbed positions" width="860">
  <br><br>
  <img src="docs/assets/scientific/10-performance-comparison.svg" alt="Pipeline wall-clock time and throughput benchmark from 100 to 1,000,000 samples before and after optimization" width="860">
</div>

</details>

Full verification details and known gaps are maintained in [PROJECT_STATUS.md](PROJECT_STATUS.md), [docs/VALIDATION_REPORT.md](docs/VALIDATION_REPORT.md), and [docs/KNOWN_LIMITATIONS.md](docs/KNOWN_LIMITATIONS.md).

---

## Reports & testing

### Standalone offline HTML reports

Every assessment emits a self-contained HTML report with vendored Plotly.js (no internet or CDN required), containing:
- Extrapolated hot-spot stress histories & rainflow cycle histograms
- Variable-amplitude S-N curve & per-bin Miner damage contributions
- Reference-distance deterministic sensitivity sweeps
- Input/configuration SHA-256 checksums, deterministic metadata, and volatile runtime audit records

### Running tests

```powershell
# Full release suite (52 unit tests across 12 suites)
ctest --test-dir build/release --output-on-failure

# Core-only build
ctest --test-dir build/core --output-on-failure

# Validate SVG diagram quality and markdown references
python tools/validate_diagrams.py
```

---

## Documentation

| Category | Document | Description |
|---|---|---|
| **Guides** | [User Guide](docs/USER_GUIDE.md) | End-to-end GUI and CLI assessment workflows |
| | [Developer Guide](docs/DEVELOPER_GUIDE.md) | Build presets, toolchain setup, and code conventions |
| | [Refined FEA Workflow](docs/FEA_REFINED_WORKFLOW.md) | External Gmsh and CalculiX orchestration |
| **Architecture** | [System Architecture](docs/ARCHITECTURE.md) | Structural boundaries and design rationale |
| | [Architecture Atlas](docs/architecture/README.md) | 20 source-grounded C4, UML, and runtime SVG diagrams |
| **Science & QA** | [Mathematical Model](docs/MATHEMATICAL_MODEL.md) | Extrapolation, rainflow, S-N, and Miner equations |
| | [Scientific Plot Catalog](docs/visualization/SCIENTIFIC_PLOTS.md) | Ground-truth SVG plots and data provenance |
| | [Validation Scope](docs/VALIDATION_REPORT.md) | Verification vs. validation boundary and AV1–AV10 |
| | [Known Limitations](docs/KNOWN_LIMITATIONS.md) | Explicit scope boundaries and pending work |
| | [Thesis Traceability](docs/THESIS_TRACEABILITY.md) | Mapping from `thesis_preview.pdf` to C++ modules |
| | [Reproducibility](docs/REPRODUCIBILITY.md) | Deterministic execution and checksum tracking |
| | [Research References](docs/RESEARCH_REFERENCES.md) | IIW recommendations and literature basis |

### French academic dossier (`docs/projet/`)

Complete 6-stage French engineering and software-design dossier accompanying the academic project, plus a reproducible demonstration guide:

| Document | Details | Read more |
|---|---|---|
| **Étape 1 — Étude des besoins** | Contexte du point chaud soudé, acteurs concernés (ingénieur structures, fatigue, chercheur, mainteneur), objectifs vérifiables (`F-001` à `F-011`) et contraintes techniques, scientifiques et de fiabilité. | [Read more →](docs/projet/01-etude-des-besoins.md) |
| **Étape 2 — Analyse fonctionnelle** | Identification des acteurs externes (Gmsh, CalculiX, système de fichiers), cas d'utilisation (`UC-01` à `UC-07`), scénarios nominaux/d'erreur (`Result<T, Error>`) et menu terminal `--interactive`. | [Read more →](docs/projet/02-analyse-fonctionnelle.md) |
| **Étape 3 — Conception orientée objet** | Modèle objet (`ExtrapolationStrategy`, `StressDataset`, `RainflowCounter`, `SNCurve`, `MinerDamageCalculator`, `AssessmentService`, `FEAExecutionService`), invariants, relations de composition et polymorphisme. | [Read more →](docs/projet/03-conception-orientee-objet.md) |
| **Étape 4 — Implémentation en C++** | Architecture du noyau statique `hsa_core` (sans Qt), encapsulation, gestion mémoire RAII (`std::unique_ptr`, `QProcess`), surcharges de `AssessmentService::run`, `std::span` et qualité C++20. | [Read more →](docs/projet/04-implementation-cpp.md) |
| **Étape 5 — Tests et validation** | Stratégie GoogleTest & CTest, couverture des cas nominaux et d'erreur (`NaN`, temps dupliqués, distances invalides), vérifications analytiques `AV1–AV4`, distinction vérification logicielle vs validation physique et suivi des anomalies. | [Read more →](docs/projet/05-tests-et-validation.md) |
| **Étape 6 — Documentation et présentation** | Synthèse du système (`hsa_core`, GUI Qt 6, CLI11), récapitulatif des relations UML (héritage, composition, dépendance) et déroulé structuré de la soutenance/démonstration. | [Read more →](docs/projet/06-documentation-et-presentation.md) |
| **Guide de démonstration** | Procédure pas à pas pour la soutenance : compilation Release, commandes CLI (`validate`, `run`, `verify`, `--interactive`), lecture du rapport HTML hors ligne, prise en main de la GUI et tests d'erreurs attendues. | [Read more →](docs/projet/guide-demonstration.md) |

---

## Technology stack

| Layer | Technology |
|---|---|
| **Core language** | C++20 (`hsa_core` static library) |
| **Desktop UI** | Qt 6 Widgets, custom semantic theme tokens, SVG assets |
| **Build system** | CMake 3.21+, Ninja, presets (`windows-release`, `core-only`) |
| **CLI & JSON** | CLI11, `nlohmann/json`, JSON Schema v1.0 |
| **Testing** | GoogleTest, CTest, analytical verifications `AV1–AV10` |
| **Reporting** | Vendored offline Plotly.js + SHA-256 provenance |
| **External FEA** | Gmsh (meshing) & CalculiX `ccx_i8` (solver) |

---

## Citation

If this repository is used in academic or engineering work, please cite the accompanying `thesis_preview.pdf` and record both the HSA-UQ schema version (`1.0`) and the `thesis_four_point` rainflow convention:

```bibtex
@software{hsa_uq_2026,
  title   = {HSA-UQ: Numerical Sensitivity and Uncertainty Quantification for Welded-Structure Hot-Spot Fatigue Assessment},
  url     = {https://github.com/YJoestar/HSA-UQ},
  version = {1.0.0},
  year    = {2026},
  note    = {Schema v1.0; thesis\_four\_point rainflow convention}
}
```

---

## License

Released under the **MIT License** — see [LICENSE](LICENSE).

The accompanying `thesis_preview.pdf` remains the intellectual property of its author and is included for academic reference only.
