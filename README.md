# HSA-UQ

<div align="center">

<img src="docs/assets/illustrations/project-hero.svg" alt="HSA-UQ hero: welded structure with stress converging at the weld toe" width="700">

**Numerical sensitivity and uncertainty quantification for welded-structure hot-spot fatigue assessment**

[![CI](https://github.com/YJoestar/HSA-UQ/actions/workflows/ci.yml/badge.svg)](https://github.com/YJoestar/HSA-UQ/actions/workflows/ci.yml)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-245A7A?logo=cplusplus&logoColor=white)](CMakeLists.txt)
[![Qt 6](https://img.shields.io/badge/Qt-6-0F766E?logo=qt&logoColor=white)](CMakeLists.txt)
[![License: MIT](https://img.shields.io/badge/License-MIT-526174.svg)](LICENSE)

[Overview](#overview) · [Quick start](#quick-start) · [Scientific method](#scientific-method) · [Architecture](#architecture) · [Implemented capabilities](#implemented-capabilities) · [Evidence and status](#evidence-and-status) · [Documentation](#documentation)

</div>

> [!IMPORTANT]
> **HSA-UQ is a numerical post-processing and assessment framework, not a general-purpose finite-element solver.** Gmsh and CalculiX are external tools used by the refined FEA workflow. Synthetic demonstration data exercises software behavior — it is not experimental fatigue evidence.

---

## Overview

HSA-UQ implements a traceable C++20 pipeline for welded-structure fatigue assessment. It takes exported stress histories, applies documented numerical methods, and produces auditable fatigue assessment results.

<div align="center">
<img src="docs/assets/readme/assessment-pipeline.svg" alt="HSA-UQ assessment pipeline: seven stages from validation to reporting" width="900">
</div>

*The desktop application and CLI share the same Qt-independent `hsa_core` library. Standard assessments run in process; the refined FEA path orchestrates Gmsh and CalculiX externally.*

The pipeline performs seven documented stages:

| Stage | Operation | Output |
|---|---|---|
| **1 · Validate** | Check schema and CSV; record SHA-256 of both files | Validated input |
| **2 · Extrapolate** | IIW linear or quadratic weights at every time sample | Hot-spot stress history |
| **3 · Rainflow** | `thesis_four_point` cycle counting (full = 1.0, residual = 0.5) | Cycle histogram |
| **4 · Evaluate S-N** | Configured IIW FAT curve branches | Fatigue lives per bin |
| **5 · Thickness** | `(tref/t)^nt` correction when `t > tref` | Corrected stress history |
| **6 · Accumulate** | Palmgren–Miner `D = Σ n_k/N_k` per bin | Damage result |
| **7 · Report** | JSON/CSV audit data + offline HTML report | Reproducible artifacts |

---

## Quick start

### Windows — MSYS2 UCRT64

Install CMake, Ninja, a C++20 compiler, Qt 6, GoogleTest, and CLI11. For FEA workflows, Gmsh and CalculiX are also required.

```powershell
git clone https://github.com/YJoestar/HSA-UQ.git
cd HSA-UQ

cmake --preset windows-release
cmake --build build/release --config Release --parallel
ctest --test-dir build/release --output-on-failure
```

Launch the desktop application:

```powershell
.\build\release\bin\hsa-uq-desktop.exe
```

Try the CLI:

```powershell
.\build\release\bin\hsa-uq-cli.exe info
.\build\release\bin\hsa-uq-cli.exe validate examples\demo\assessment.json
.\build\release\bin\hsa-uq-cli.exe run examples\demo\assessment.json --out reports\demo
.\build\release\bin\hsa-uq-cli.exe verify
.\build\release\bin\hsa-uq-cli.exe fea status
```

For an interactive terminal menu:

```powershell
.\build\release\bin\hsa-uq-cli.exe --interactive
```

For a core-and-CLI build without Qt:

```powershell
cmake --preset core-only
cmake --build build/core --config Release --parallel
```

> Bundled demo outputs are **synthetic** and exist to exercise software behavior. They are not experimental fatigue evidence.

---

## Scientific method

### Hot-spot extrapolation

The weld-toe stress is recovered from reference positions normalized by plate thickness $t$. The implemented formulas retain exact rational coefficients — no rounding for computation.

<div align="center">
<img src="docs/assets/illustrations/welded-joint-concept.svg" alt="IIW type-a welded joint showing reference distances 0.4t, 0.9t, 1.0t, 1.4t relative to plate thickness t and the weld toe" width="700">
</div>

**General weighted form**

$$
\sigma_{\mathrm{hs}}(t_i)=\sum_{j=1}^{n_p}w_j(r_j)\sigma_j(t_i),
\qquad
\sum_{j=1}^{n_p}w_j=1
$$

| Method | Reference positions | Exact weights |
|---|---|---|
| Linear IIW type-a | $0.4t$, $1.0t$ | $5/3$, $-2/3$ |
| Quadratic IIW type-a | $0.4t$, $0.9t$, $1.4t$ | $63/25$, $-56/25$, $18/25$ |

The extrapolated history is evaluated at every stress sample, then rainflow counting runs on the corrected history — not per reference point.

### Rainflow and fatigue

The `thesis_four_point` convention uses plateau compression, four-point comparisons, pair removal, and residual handling. Full cycles receive weight $1.0$ and residual half cycles receive weight $0.5$.

The configured S-N curve includes a primary slope $m_1$, secondary variable-amplitude slope $m_2$, knee stress $\Delta\sigma_D$, and cut-off stress $\Delta\sigma_L$. Ranges below the cut-off add no damage.

<div align="center">
<img src="docs/assets/scientific/06-configured-sn-curve.svg" alt="Configured variable-amplitude IIW FAT-class S-N curve showing primary and secondary branches, knee stress, and cut-off stress" width="700">
</div>

**Palmgren–Miner**

$$
D=\sum_k\frac{n_k}{N_k},
\qquad
n_k=c_k w_k
$$

A result $D \ge 1$ is reported as a conventional design criticality index. It is not a universal physical failure threshold. Reference-distance robustness outputs are deterministic sensitivity results, not probabilistic uncertainty bounds.

---

## Implemented capabilities

| Capability | Status | Notes |
|---|---|---|
| IIW linear extrapolation | Implemented | Exact weights $5/3$, $-2/3$ |
| IIW quadratic extrapolation | Implemented | Exact weights $63/25$, $-56/25$, $18/25$ |
| `thesis_four_point` rainflow | Implemented | Full $1.0$, residual $0.5$ |
| IIW FAT S-N curves | Implemented | Primary/secondary branches, knee, cut-off |
| Thickness correction | Implemented | Identity at `tref`; correction above it |
| Palmgren–Miner accumulation | Implemented | Per-bin contributions and criticality |
| Reference-distance robustness | Implemented | Nominal, corners, and sampled combinations |
| Qt 6 desktop interface | Implemented | Light/dark themes and SVG icons |
| CLI | Implemented | `info`, `validate`, `verify`, `run`, `fea` |
| Offline HTML reports | Implemented | Local vendored Plotly, JSON and audit data |
| Gmsh/CalculiX workflow | Partial | Executed cases exist; twelve-run matrix incomplete |
| 3D mesh viewer | Partial | Qt wireframe only; no stress contours |

---

## Architecture

`hsa_core` is a static C++20 library containing domain, application, infrastructure, and reporting code. It has no Qt dependency and is linked by both executables.

<div align="center">
<img src="docs/assets/architecture/01-system-context.svg" alt="HSA-UQ system context: desktop and CLI share the hsa_core library; Gmsh and CalculiX are external tools" width="900">
</div>

| Source area | Responsibility |
|---|---|
| `src/domain/` | Extrapolation, rainflow, S-N, thickness, damage, robustness |
| `src/application/` | Assessment orchestration and repositories |
| `src/infrastructure/` | JSON, CSV, SHA-256, audit and serialization |
| `src/reporting/` | Offline HTML report generation |
| `src/cli/` | CLI11 command interface |
| `src/gui/` | Qt 6 pages, mesh viewer, plots and theming |

The normal desktop assessment is synchronous and in process. The refined FEA workflow uses `QProcess` asynchronously and crosses into external Gmsh/CalculiX processes.

<div align="center">
<img src="docs/assets/architecture/17-runtime-sequences.svg" alt="Observed runtime paths: CLI and desktop share the C++ core in-process; refined FEA is asynchronous via QProcess" width="900">
</div>

See the [architecture catalog](docs/architecture/README.md) for source-linked diagrams and data flow.

---

## Evidence and status

The repository distinguishes verification, validation, synthetic demonstrations, and solver-derived observations:

| Evidence type | Meaning |
|---|---|
| **Verification** | Confirms the implementation against a documented algorithm or analytical value |
| **Validation** | Requires independent or experimental comparison |
| **Synthetic** | Demonstrates software behavior without scientific validation claims |
| **Solver-derived** | Generated by Gmsh/CalculiX and explicitly identified as such |

Current local verification status:

- 52 unit tests across 12 suites passed.
- `windows-release` and `core-only` CMake presets are available.
- Light/dark UI acceptance and WCAG checks have been recorded.
- A refined Gmsh/CalculiX workflow has been exercised with two geometry variants.
- The two variants are **not** a mesh-convergence study.
- Generated refined histories include documented synthetic scaling and are not measured loading.

<div align="center">
<img src="docs/assets/scientific/02-extrapolated-histories.svg" alt="Extrapolated hot-spot stress histories: linear and quadratic IIW extrapolation plus their difference" width="900">
</div>

*Synthetic demonstration data; not solver-derived experimental evidence.*

Full details are maintained in [PROJECT_STATUS.md](PROJECT_STATUS.md), [docs/VALIDATION_REPORT.md](docs/VALIDATION_REPORT.md), and [docs/KNOWN_LIMITATIONS.md](docs/KNOWN_LIMITATIONS.md).

---

## Testing

```powershell
ctest --test-dir build/release --output-on-failure
```

The unit suite covers extrapolation, rainflow, S-N curves, Miner damage, thickness correction, stress histories, robustness, configuration, serialization, and infrastructure behavior. Analytical verifications AV1–AV10 are implemented.

For the core-only build:

```powershell
ctest --test-dir build/core --output-on-failure
```

---

## Reports

Reports are standalone HTML documents. Plotly.js is vendored, so reports require no CDN.

They include:

- Extrapolated stress history
- Rainflow cycle histogram
- S-N and damage summaries
- Robustness and reference-distance results
- Configuration and provenance metadata
- SHA-256 input/configuration checksums
- Deterministic and volatile audit records

---

## Documentation

| Topic | Document |
|---|---|
| User workflow | [docs/USER_GUIDE.md](docs/USER_GUIDE.md) |
| Build and development | [docs/DEVELOPER_GUIDE.md](docs/DEVELOPER_GUIDE.md) |
| System architecture | [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) |
| Diagram catalog | [docs/architecture/README.md](docs/architecture/README.md) |
| Mathematical model | [docs/MATHEMATICAL_MODEL.md](docs/MATHEMATICAL_MODEL.md) |
| Scientific plots | [docs/visualization/SCIENTIFIC_PLOTS.md](docs/visualization/SCIENTIFIC_PLOTS.md) |
| Refined FEA workflow | [docs/FEA_REFINED_WORKFLOW.md](docs/FEA_REFINED_WORKFLOW.md) |
| Validation scope | [docs/VALIDATION_REPORT.md](docs/VALIDATION_REPORT.md) |
| Known limitations | [docs/KNOWN_LIMITATIONS.md](docs/KNOWN_LIMITATIONS.md) |
| Research references | [docs/RESEARCH_REFERENCES.md](docs/RESEARCH_REFERENCES.md) |
| Thesis traceability | [docs/THESIS_TRACEABILITY.md](docs/THESIS_TRACEABILITY.md) |
| Reproducibility | [docs/REPRODUCIBILITY.md](docs/REPRODUCIBILITY.md) |

### French academic dossier

- [Étape 1 — Étude des besoins](docs/projet/01-etude-des-besoins.md)
- [Étape 2 — Analyse fonctionnelle](docs/projet/02-analyse-fonctionnelle.md)
- [Étape 3 — Conception orientée objet](docs/projet/03-conception-orientee-objet.md)
- [Étape 4 — Implémentation en C++](docs/projet/04-implementation-cpp.md)
- [Étape 5 — Tests et validation](docs/projet/05-tests-et-validation.md)
- [Étape 6 — Documentation et présentation](docs/projet/06-documentation-et-presentation.md)
- [Guide de démonstration](docs/projet/guide-demonstration.md)

---

## Technology

| Area | Technology |
|---|---|
| Language | C++20 |
| Desktop | Qt 6 Widgets, SVG |
| Build | CMake 3.21+, Ninja, presets |
| CLI | CLI11 |
| JSON | nlohmann/json |
| Tests | GoogleTest, CTest |
| Reports | Vendored Plotly.js |
| Meshing | Gmsh (external) |
| Solver | CalculiX / `ccx_i8` (external) |

---

## Citation

If this repository is used in academic work, cite the accompanying `thesis_preview.pdf` and record the HSA-UQ schema version and `thesis_four_point` rainflow convention used in the assessment.

---

## License

MIT. See [LICENSE](LICENSE).

The accompanying `thesis_preview.pdf` remains the intellectual property of its author and is included for reference only.
