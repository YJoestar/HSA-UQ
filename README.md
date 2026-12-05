# HSA-UQ

<img src="docs/assets/logo/hsa-uq-mark.svg" alt="HSA-UQ application mark" width="64" align="left">

**Numerical sensitivity and uncertainty quantification for welded-structure hot-spot fatigue assessment**

HSA-UQ is a C++20 desktop and CLI scientific framework for processing structural hot-spot stress histories, applying IIW-style extrapolation, rainflow cycle counting, S-N fatigue evaluation, thickness correction, Miner damage accumulation, and deterministic sensitivity studies.

<br clear="left">

[![CI](https://github.com/YJoestar/HSA-UQ/actions/workflows/ci.yml/badge.svg)](https://github.com/YJoestar/HSA-UQ/actions/workflows/ci.yml)
![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C)
![Qt 6](https://img.shields.io/badge/Qt-6.12-41CD52)
![CMake](https://img.shields.io/badge/CMake-3.21%2B-064F8C)
![License](https://img.shields.io/badge/License-MIT-yellow)

> HSA-UQ is a numerical assessment framework, not a general-purpose finite-element solver. Gmsh and CalculiX are external components; HSA-UQ consumes and processes engineering stress data.

## Application preview

| Overview | Assessment results |
|---|---|
| ![HSA-UQ overview with synthetic demonstration project](docs/assets/screenshots/application-overview.png) | ![HSA-UQ results page with synthetic demonstration results](docs/assets/screenshots/results-light.png) |

Screenshots show the bundled synthetic demonstration. They are illustrative software outputs, not experimental fatigue evidence or CalculiX validation.

## Why HSA-UQ?

Structural fatigue assessment often depends on stress values recovered near weld toes. The result can vary with:

- The reference points used for extrapolation.
- Linear or quadratic interpolation methodology.
- Rainflow counting convention.
- Mesh density and weld representation.
- Plate thickness correction.
- Sensitivity to input and reference-distance uncertainty.

HSA-UQ makes these choices explicit, validates inputs, applies a documented calculation pipeline, and records provenance and audit checksums.

## Implemented capabilities

| Capability | Implementation status | Evidence |
|---|---|---|
| IIW linear extrapolation | Implemented and verified | Exact weights `5/3` and `-2/3` |
| IIW quadratic extrapolation | Implemented and verified | Exact weights `63/25`, `-56/25`, `18/25` |
| Stress-history processing | Implemented and verified | Extrapolation before rainflow |
| Documented rainflow counting | Implemented and verified | `thesis_four_point` convention |
| IIW FAT S-N branches | Implemented and verified | CA/VA branches, knee and cut-off |
| Thickness correction | Implemented and verified | `t > tref` correction only |
| Palmgren–Miner damage | Implemented and verified | Per-bin cycles, total damage and criticality |
| Reference-distance robustness | Implemented and verified | Nominal, corners and sampled combinations |
| Mesh sensitivity and GCI | Implemented | Monotonicity-gated apparent-order analysis |
| Qt 6 desktop interface | Implemented | Windows build with light/dark themes |
| CLI | Implemented | `info`, `verify`, `validate`, `run`, `fea` commands |
| Offline HTML report | Implemented and verified | Vendored Plotly, JSON and audit outputs |
| Gmsh/CalculiX orchestration | Partial / external execution | Runs 01–02 completed; medium/refined pending |

## Analysis workflow

![HSA-UQ FE-to-fatigue and numerical assessment workflow](docs/assets/diagrams/analysis-workflow.svg)

The engineering workflow is deliberately bounded:

1. Gmsh generates an external mesh.
2. CalculiX solves the external finite-element model.
3. A stress history or nodal field is exported and validated.
4. HSA-UQ applies reference-point extrapolation.
5. HSA-UQ applies rainflow counting and S-N evaluation.
6. Thickness correction and Miner damage are calculated.
7. Sensitivity, robustness, audit and report outputs are generated.

## Technical methodology

### Linear extrapolation

```text
σ_hs = (5/3) σ_0.4t - (2/3) σ_1.0t
```

The implementation's exact form uses the IIW reference positions `0.4t` and `1.0t`, with weights `5/3` and `-2/3`.

### Quadratic extrapolation

```text
σ_hs = (63/25) σ_0.4t - (56/25) σ_0.9t + (18/25) σ_1.4t
```

Exact rational coefficients are retained in calculations. Display rounding does not replace stored coefficients.

### Rainflow convention

The `thesis_four_point` convention follows the thesis Appendix A procedure: plateau compression, four-point comparisons, pair removal, full-cycle weight `1.0`, and residual half-cycle weight `0.5`.

It is not described as identical to every implementation labelled ASTM or Amzallag rainflow.

### Damage accumulation

```text
D = Σ n_i / N_i
```

A total `D >= 1` is reported as a conventional criticality design index. It is not presented as a universal physical failure threshold.

Reference-distance robustness results are deterministic sensitivity bounds, not rigorous interval propagation or a physical uncertainty model.

## Software architecture

![HSA-UQ layered software architecture](docs/assets/diagrams/software-architecture.svg)

The core is Qt-independent:

- `src/domain/` — extrapolation, rainflow, S-N curves, thickness, damage and robustness.
- `src/application/` — assessment orchestration and repositories.
- `src/infrastructure/` — JSON, CSV, SHA-256, audit and report infrastructure.
- `src/reporting/` — standalone offline HTML report generation.
- `src/cli/` — CLI11 command interface.
- `src/gui/` — Qt 6 desktop presentation and theming.

See [Architecture](docs/ARCHITECTURE.md) and [Developer Guide](docs/DEVELOPER_GUIDE.md).

## Technology stack

| Area | Technology |
|---|---|
| Language | C++20 |
| Desktop UI | Qt 6 Widgets and SVG |
| Build system | CMake 3.21+, Ninja, CMake presets |
| CLI | CLI11 |
| JSON | nlohmann/json |
| Tests | GoogleTest |
| Reporting | Plotly.js vendored locally |
| External meshing | Gmsh |
| External solver | CalculiX / `ccx_i8` |

The exact tested local toolchain includes MSYS2 UCRT64, GCC/g++ 16.2, CMake 4.5.1 and Qt 6.12.1.

## Quick start

### Windows, MSYS2 UCRT64

```powershell
git clone https://github.com/YJoestar/HSA-UQ.git
cd HSA-UQ

# Configure and build the Release preset
cmake --preset windows-release
cmake --build build/release --config Release --parallel

# Run tests
ctest --test-dir build/release --output-on-failure
```

Run the desktop application:

```powershell
.\build\release\bin\hsa-uq-desktop.exe
```

Run the CLI:

```powershell
.\build\release\bin\hsa-uq-cli.exe info
.\build\release\bin\hsa-uq-cli.exe validate examples\demo\assessment.json
.\build\release\bin\hsa-uq-cli.exe run examples\demo\assessment.json --out reports\demo
```

Core-only builds are available through the `core-only` CMake preset and do not require Qt:

```powershell
cmake --preset core-only
cmake --build build/core --config Release --parallel
```

Prerequisites for the Windows build are CMake, a C++20 compiler, Qt 6, GoogleTest and CLI11. Gmsh and CalculiX are optional runtime tools for FEA workflows.

## Example

The bundled demo is synthetic and can be validated with:

```powershell
.\build\release\bin\hsa-uq-cli.exe validate examples\demo\assessment.json
.\build\release\bin\hsa-uq-cli.exe run examples\demo\assessment.json --out reports\demo
```

This produces an assessment JSON, standalone HTML report, configuration record and deterministic/volatile audit data when executed with the expected repository resources.

## Reports

Reports are self-contained HTML documents. Plotly.js is bundled locally, so the report does not require a CDN. The report includes:

- Extrapolated stress history.
- Rainflow cycle histogram.
- S-N and damage summary.
- Robustness and reference-distance results.
- Configuration and provenance metadata.

<div>
<img src="docs/ui/redesign/results-light.png" alt="HSA-UQ assessment results interface" width="49%">
<img src="docs/ui/redesign/assessment-configuration-light.png" alt="HSA-UQ assessment configuration interface" width="49%">
</div>

## Testing and verification

```powershell
ctest --test-dir build/release --output-on-failure
```

The unit suite covers extrapolation, rainflow, S-N curves, Miner damage, thickness correction, stress histories, robustness, configuration, serialization and infrastructure behavior. Analytical verifications AV1–AV10 are implemented.

The project distinguishes:

- **Verification:** checking correct implementation of documented algorithms.
- **Validation:** demonstrating that the physical model agrees with experimental or independent reference evidence.
- **Synthetic demonstration:** exercising software behavior without scientific validation claims.

## FEA status

Gmsh and CalculiX integration exists as external-tool orchestration and result processing. It is not a general-purpose FEM implementation inside HSA-UQ.

Current evidence:

- Gmsh 4.15.2 detected.
- CalculiX 2.23 `ccx_i8` detected.
- Coarse runs 01–02 produced valid `.frd` output.
- Medium/refined runs remain compute-time limited.
- Mesh and stress-contour integration remains partial and must not be presented as complete.

See [Environment Audit](docs/fea/ENVIRONMENT_AUDIT.md), [Known Limitations](docs/KNOWN_LIMITATIONS.md), and [Project Status](PROJECT_STATUS.md).

## Documentation

| Document | Purpose |
|---|---|
| [Architecture](docs/ARCHITECTURE.md) | Layering and dependency structure |
| [Mathematical Model](docs/MATHEMATICAL_MODEL.md) | Implemented equations |
| [User Guide](docs/USER_GUIDE.md) | GUI and CLI usage |
| [Developer Guide](docs/DEVELOPER_GUIDE.md) | Build and development |
| [Validation Report](docs/VALIDATION_REPORT.md) | Verification scope and limits |
| [Known Limitations](docs/KNOWN_LIMITATIONS.md) | Verified, partial and deferred capabilities |
| [Engineering Audit](docs/engineering/FINAL_AUDIT.md) | Engineering quality review |

## License

MIT. See [LICENSE](LICENSE).

The accompanying `thesis_preview.pdf` remains the intellectual property of its author and is included for reference only.

## Citation

If this repository is used in academic work, cite the accompanying thesis `thesis_preview.pdf` and record the HSA-UQ schema version and `thesis_four_point` rainflow convention used in the assessment.
