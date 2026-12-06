# HSA-UQ

<div align="center">

<img src="docs/assets/logo/hsa-uq-mark.svg" alt="HSA-UQ project mark" width="72">

**Deterministic hot-spot fatigue assessment and sensitivity analysis for welded structures**

C++20 core · Qt 6 desktop application · CLI · standalone offline reports

[![CI](https://img.shields.io/github/actions/workflow/status/YJoestar/HSA-UQ/ci.yml?branch=main&style=flat-square&logo=github)](https://github.com/YJoestar/HSA-UQ/actions/workflows/ci.yml)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-1E567A?style=flat-square&logo=cplusplus&logoColor=white)](CMakeLists.txt)
[![Qt 6](https://img.shields.io/badge/Qt-6-0F766E?style=flat-square&logo=qt&logoColor=white)](CMakeLists.txt)
[![CMake](https://img.shields.io/badge/CMake-3.21%2B-475569?style=flat-square&logo=cmake&logoColor=white)](CMakePresets.json)
[![Tests](https://img.shields.io/badge/Unit%20tests-52%2F52%20passing-0F766E?style=flat-square)](docs/VALIDATION_REPORT.md)
[![License: MIT](https://img.shields.io/badge/License-MIT-475569?style=flat-square)](LICENSE)

[What it is](#what-hsa-uq-is-and-is-not) · [Screenshots](#application) · [Method](#method) · [Quick start](#quick-start) · [Evidence](#evidence-and-verification) · [Limitations](#limitations-and-scope) · [Documentation](#documentation) · [Citation](#citation)

</div>

> [!IMPORTANT]
> **Intended use.** HSA-UQ is a numerical post-processor and verification framework for IIW type-a structural hot-spot fatigue screening of welded plates. It is **not** a finite-element solver, a design-certification package, or a substitute for experimental validation. The bundled demonstration datasets are synthetic. Do not use a result from this repository as the sole basis for a safety-critical design decision.

> [!NOTE]
> **The “UQ” in the name.** The suffix is retained for project continuity. The implemented analysis is **deterministic sensitivity and numerical verification**. It does not propagate probability distributions, draw random variables, or produce statistical confidence intervals. “Sensitivity” here means deterministic sweeps over reference-distance intervals.

## What HSA-UQ is and is not

HSA-UQ ingests surface-stress histories (sampled time series or reversal sequences) at normalized distances behind a weld toe, extrapolates a hot-spot history entry by entry, applies IIW thickness scaling, counts cycles with a documented four-point convention, evaluates variable-amplitude FAT-class S-N curves, accumulates Palmgren–Miner damage, and writes traceable JSON/CSV artifacts plus a standalone offline HTML report.

| HSA-UQ **is** | HSA-UQ **is not** |
|---|---|
| A deterministic post-processor for IIW type-a hot-spot fatigue assessment | A probabilistic uncertainty-quantification engine |
| A numerical verification and sensitivity framework with auditable outputs | A general-purpose finite-element solver |
| An orchestrator for an optional external Gmsh/CalculiX handoff | A validated predictor of experimental fatigue life |
| A C++20 library shared by a Qt 6 desktop UI and a CLI | A certified design or code-compliance tool |

The reference implementation follows the IIW 2024 hot-spot procedure as specified in the accompanying thesis. Only welded-plate, type-a hot spots are in scope.

### Capabilities

Status labels describe what has been exercised in this repository; they are not a certification.

| Capability | Status | Notes |
|---|---|---|
| IIW linear extrapolation | Implemented, verified | Analytical checks `AV1` and `AV3`; nominal weights `5/3`, `−2/3` |
| IIW quadratic extrapolation | Implemented, verified | Analytical checks `AV2` and `AV4`; nominal weights `63/25`, `−56/25`, `18/25` |
| Per-sample extrapolation before rainflow | Implemented, verified | Stress-history regression test covers ordering |
| Thickness correction | Implemented, verified | `AV10` and `X2`; identity at `t_ref` |
| `thesis_four_point` rainflow | Implemented, verified | `AV5` reproduces the Appendix A example; not equivalent to py_fatigue |
| FAT-class S-N curves (CA and VA) | Implemented, verified | `AV6–AV8`; knee and cut-off behaviour checked |
| Palmgren–Miner damage | Implemented, verified | `AV9`; `D ≥ 1` is a design index, not a physical threshold |
| Reference-distance sensitivity | Implemented | Deterministic sweeps and containment flags; not probabilistic |
| Mesh-sensitivity / GCI mathematics | Implemented | No convergence result is claimed; the twelve-run FEA matrix is incomplete |
| Qt 6 desktop application | Implemented | 18/18 UI acceptance checks; real screenshots in this README |
| Command-line interface | Implemented | `info`, `validate`, `verify`, `run`, `fea` |
| Offline HTML reports | Implemented | Vendored Plotly.js; no CDN required |
| Gmsh / CalculiX workflow | Partial | Two refined cases executed; full matrix incomplete |
| 3D mesh viewer | Partial | Rotatable wireframe only; no contour rendering |
| py_fatigue comparison | Executed, non-equivalent | Comparison is documented; equivalence is not claimed |
| Experimental fatigue validation | Not performed | No experimental evidence is claimed |

## Application

The screenshots below are captures of the running Qt 6 desktop application. They document the interface, not engineering validation. Dark-theme captures and the full capture/contrast records are in [`docs/ui/redesign/`](docs/ui/redesign/).

<table>
  <tr>
    <td align="center" width="50%">
      <img src="docs/ui/redesign/overview-light.png" alt="HSA-UQ desktop application, overview page, light theme" width="480"><br>
      <sub><strong>Overview</strong></sub>
    </td>
    <td align="center" width="50%">
      <img src="docs/ui/redesign/dataset-import-light.png" alt="HSA-UQ desktop application, dataset import page, light theme" width="480"><br>
      <sub><strong>Dataset import</strong></sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="docs/ui/redesign/assessment-configuration-light.png" alt="HSA-UQ desktop application, assessment configuration page, light theme" width="480"><br>
      <sub><strong>Assessment configuration</strong></sub>
    </td>
    <td align="center" width="50%">
      <img src="docs/ui/redesign/results-light.png" alt="HSA-UQ desktop application, results page, light theme" width="480"><br>
      <sub><strong>Results</strong></sub>
    </td>
  </tr>
</table>

<sub>Captured from the running application on 2026-12-05 at 1920×1061 (Qt widget grab, not a screen capture). Light theme shown; matching dark-theme captures are available in `docs/ui/redesign/`.</sub>

The desktop application provides pages for overview, dataset import, assessment configuration, results, sensitivity, mesh study, the FEA monitor, history, and settings. The interface is built with semantic theme tokens and has both light and dark variants. The refined FEA workflow is monitored asynchronously; the built-in mesh viewer is a rotatable wireframe only.

## Assessment workflow

<div align="center">
  <img src="docs/assets/readme/assessment-pipeline.svg" alt="Seven-stage HSA-UQ assessment pipeline: validate, extrapolate, thickness correction, rainflow counting, S-N evaluation, damage accumulation, and reporting" width="900">
</div>

<sub>Schematic of the implemented pipeline (`src/domain/pipeline.cpp`); an illustration, not a runtime trace.</sub>

| # | Stage | Implemented behaviour |
|---|---|---|
| 1 | **Validate** | Check the versioned JSON configuration and CSV dataset; reject non-finite values and non-increasing time; hash configuration and dataset with SHA-256. |
| 2 | **Extrapolate** | Apply IIW linear or quadratic weights at **every time sample**; comparison mode runs both methods. |
| 3 | **Thickness** | Apply `(t_ref / t)^n_t` only when `t > t_ref`; otherwise use a factor of exactly `1.0`. |
| 4 | **Rainflow** | Count cycles with the documented `thesis_four_point` convention: full cycles weight `1.0`, residual half-cycles weight `0.5`. |
| 5 | **Evaluate S-N** | Evaluate the configured FAT class with primary slope `m1` and, for VA analysis, secondary slope `m2` between knee and cut-off. |
| 6 | **Accumulate** | Compute per-bin Palmgren–Miner contributions and total `D`; optionally run deterministic reference-distance sweeps. |
| 7 | **Report** | Write results JSON, per-method CSVs, deterministic/volatile audit records, and a standalone offline HTML report. |

## Method

### Hot-spot extrapolation

Structural hot-spot stress at the weld toe is extrapolated from surface stresses at normalized reference positions. The computation is performed on the sampled history before thickness correction and cycle counting:

$$
\sigma_{\mathrm{hs}}(t_i)=\sum_{j=1}^{n_p}w_j\,\sigma_j(t_i),
\qquad
\sum_{j=1}^{n_p}w_j=1 .
$$

| Method | Reference positions | Nominal exact weights |
|---|---|---|
| Linear IIW type-a | $0.4t,\;1.0t$ | `5/3`, `−2/3` |
| Quadratic IIW type-a | $0.4t,\;0.9t,\;1.4t$ | `63/25`, `−56/25`, `18/25` |

<div align="center">
  <img src="docs/assets/illustrations/welded-joint-concept.svg" alt="Schematic of a welded joint showing the weld toe at x = 0 and normalized reference distances 0.4t, 0.9t, 1.0t, and 1.4t" width="860">
</div>

<sub>Conceptual IIW type-a reference-distance schematic; not to scale.</sub>

The nominal IIW weights are stored as exact rational values. When robustness or sensitivity settings use non-nominal reference distances, Lagrange weights are recomputed in double precision; the rational display values are provenance, not a claim of exact real arithmetic at those positions.

### Thickness correction

$$
\sigma_{\mathrm{hs,corr}}=
\begin{cases}
\sigma_{\mathrm{hs}}\left(\dfrac{t_{\mathrm{ref}}}{t}\right)^{n_t}, & t > t_{\mathrm{ref}},\\[6pt]
\sigma_{\mathrm{hs}}, & t \le t_{\mathrm{ref}}.
\end{cases}
$$

The demo uses $t=30\,\mathrm{mm}$, $t_{\mathrm{ref}}=25\,\mathrm{mm}$, and $n_t=0.2$, giving a factor of `0.9641925040`. The corrected history is what enters rainflow counting and S-N evaluation.

### Rainflow counting

HSA-UQ implements the four-point procedure documented in the thesis and records it as `thesis_four_point`. The implementation extracts reversals, compresses plateaus, applies the four-point range comparison, removes matched pairs, assigns weight `1.0` to full cycles and `0.5` to residual half-cycles, and reproduces the thesis Appendix A worked example.

This convention is **not claimed equivalent** to every algorithm labelled ASTM E1049 or Amzallag four-point. An executed comparison against py_fatigue 3.1.0 found non-equivalence for a constant-amplitude case: HSA-UQ produced range `150` with weight `3.5`, while py_fatigue produced range `25` with weight `3.5` (values in the comparison's stress units). That result is a warning against silently interchanging implementations; it is not evidence that the HSA-UQ convention is physically correct.

### S-N curve and Miner damage

For the primary branch, with `C1 = FAT^m1 · N_C`:

$$
N(\Delta\sigma)=C_1\,\Delta\sigma^{-m_1}.
$$

The knee stress follows from $N(\Delta\sigma_D)=N_{\mathrm{knee}}$:

$$
\Delta\sigma_D=FAT\left(\frac{N_C}{N_{\mathrm{knee}}}\right)^{1/m_1}.
$$

For variable-amplitude analysis, the secondary branch is $N=C_2\,\Delta\sigma^{-m_2}$ with $C_2=\Delta\sigma_D^{m_2}N_{\mathrm{knee}}$. The cut-off stress follows from $N(\Delta\sigma_L)=N_{\mathrm{cut}}$; in VA analysis, cycles below the cut-off contribute zero damage. Damage is accumulated as

$$
D=\sum_k \frac{n_k}{N_k}.
$$

<div align="center">
  <img src="docs/assets/scientific/06-configured-sn-curve.svg" alt="Configured variable-amplitude IIW FAT-class S-N curve for FAT 90 MPa, m1 = 3, m2 = 5, with knee at 52.6 MPa and cut-off at 33.2 MPa" width="860">
</div>

<sub>Configured variable-amplitude S-N curve for the demo (`FAT = 90 MPa`, `m1 = 3`, `m2 = 5`). Generated from the stated parameters; not a design allowable.</sub>

A reported $D \ge 1$ is a codified design criticality index, not a universal physical failure threshold. The demo remains below that index.

### Reference-distance sensitivity

The optional robustness study evaluates nominal positions, interval corners, and sampled intermediate positions. Corner evaluations at the configured interval corners are exact for those corner configurations; sampled damage through the full non-smooth pipeline is a **deterministic sensitivity range**. It is not a rigorous interval propagation through rainflow counting, and it is not a probabilistic uncertainty bound. The CLI result includes containment flags and warning text rather than presenting the samples as statistical evidence.

## Input and output contract

### Configuration

The versioned configuration schema is [`schemas/hsa_schema_1.0.json`](schemas/hsa_schema_1.0.json) (JSON Schema draft-07). A complete valid example is [`examples/demo/assessment.json`](examples/demo/assessment.json).

| Section | Required content and constraints |
|---|---|
| `schema_version` | Exactly `"1.0"`. |
| `project` | `name`; optional `assessment_id`. |
| `provenance` | `data_origin` (`analytical`, `synthetic`, `calculix_fea`, `independent_benchmark`, `experimental`), `solver`, `solver_version`, `stress_recovery`, `git_sha`; optional description and creation timestamp. |
| `geometry` | `plate_thickness_mm > 0`; `hot_spot_type` only `"a"`; `joint_family` only `"welded_plate"`. |
| `material` | `youngs_modulus_GPa > 0`; `poisson_ratio` in `[-1, 0.5]`. |
| `stress_history` | Dataset file, time column, `stress_unit` (`MPa`), optional `time_unit` (`s`), representation (`sampled` or `reversals`), and a map from reference-ratio labels to CSV headers. |
| `extrapolation` | `linear_iiw`, `quadratic_iiw`, or `comparison`; reference distances as `x/t`; rainflow convention. |
| `s_n` | `fatigue_class_mpa`, `m1`, `m2`, `N_C`, `N_knee`, `N_cut`, and `CA` or `VA` convention. |
| `thickness_correction` | `t_ref_mm` and `n_t`. |
| `robustness` (optional) | Enablement, samples per axis, and reference-distance intervals. |

The dataset path is resolved **relative to the configuration file**, not the current working directory. Linear analysis needs the `0.4` and `1.0` columns; quadratic analysis needs `0.4`, `0.9`, and `1.4`; comparison mode uses all four.

### Stress-history CSV

The bundled demo header is:

```text
time_s,sigma_0p4t_mpa,sigma_0p9t_mpa,sigma_1p0t_mpa,sigma_1p4t_mpa
```

- Delimiters are auto-detected among comma, semicolon, and tab.
- Time must be strictly increasing and unique.
- All time and stress values must be finite; `NaN` and infinity are rejected.
- Units are declared in the configuration but are **not converted**. Supply seconds and MPa values already in the declared units.
- The column names are configurable; the labels in `stress_history.columns` map normalized reference positions to actual CSV headers.

### Output artifacts

A normal `run` writes the following:

| Artifact | Purpose | Reproducibility class |
|---|---|---|
| `report.html` | Self-contained offline report with vendored Plotly.js | Generated from results; not a byte-identical audit file |
| `results.json` | Methods, hot-spot ranges, cycle bins, damage, comparison, sensitivity results | Deterministic for identical inputs, paths, and toolchain |
| `configuration.json` | Normalized copy of the effective configuration | Deterministic |
| `audit_deterministic.json` | Configuration/dataset SHA-256, schema version, sample count, deterministic result metadata | Deterministic |
| `audit_volatile.json` | Timestamp, host, operating system, compiler, build type, hardware concurrency | Intentionally volatile |
| `hot_spot_history_{linear,quadratic}_iiw.csv` | Extrapolated/corrected histories | Deterministic |
| `cycle_histogram_{linear,quadratic}_iiw.csv` | Rainflow bins and cycle weights | Deterministic |
| `damage_{linear,quadratic}_iiw.csv` | Per-bin S-N life and damage contributions | Deterministic |
| `PLOTLY_LICENSE.txt` | Vendored Plotly.js licence | Static |

`--no-report` is a **compute-only** mode: it writes no output artifacts at all. It is not an “HTML-off, everything-else-on” switch.

## Quick start

### Prerequisites

- **Core and CLI:** CMake 3.21+, Ninja, a C++20 compiler, GoogleTest, CLI11, and `nlohmann/json`.
- **Desktop UI:** Qt 6 Widgets and Qt 6 Svg.
- **Refined FEA workflow (optional):** Python 3.11+, Gmsh, and CalculiX (`ccx_i8`).

The documented and locally exercised environment is **Windows 11 with MSYS2 UCRT64** (GCC 16.2.0, Qt 6.12.1, CMake 4.5.1). The core library is Qt-independent, but cross-platform builds have not been validated in this repository.

### Build

```powershell
git clone https://github.com/YJoestar/HSA-UQ.git
cd HSA-UQ

# Desktop + CLI + tests
cmake --preset windows-release
cmake --build build/release --config Release --parallel

# Optional: core and CLI only, without Qt
cmake --preset core-only
cmake --build build/core --config Release --parallel
```

### Run

```powershell
# Desktop application
.\build\release\bin\hsa-uq-desktop.exe

# Command-line interface
.\build\release\bin\hsa-uq-cli.exe info
.\build\release\bin\hsa-uq-cli.exe validate examples\demo\assessment.json
.\build\release\bin\hsa-uq-cli.exe verify
.\build\release\bin\hsa-uq-cli.exe run examples\demo\assessment.json --out reports\demo

# External solver availability (optional FEA path)
.\build\release\bin\hsa-uq-cli.exe fea status
```

### Tests

```powershell
# Unit tests only
ctest --test-dir build/release -R hsa-uq-unit-tests --output-on-failure

# UI acceptance only
ctest --test-dir build/release -R hsa-uq-ui-acceptance --output-on-failure

# Every registered local test entry
ctest --test-dir build/release --output-on-failure
```

`ctest` registers **8 test entries**: unit tests, UI acceptance, QA smoke, QA full, combinatorial, fault injection, performance, and soak. The **52** figure refers to GoogleTest cases inside the `hsa-uq-unit-tests` binary across 12 suites; it is not the number of CTest entries and not the size of the QA campaign.

## Reproducible demonstration

Run the bundled synthetic assessment:

```powershell
.\build\release\bin\hsa-uq-cli.exe run examples\demo\assessment.json --out reports\demo
```

Recorded output (the dataset line is an absolute path in the terminal; abbreviated here):

```text
Assessment: demo-comparison
  Dataset: …\datasets\synthetic\demo_stress_history.csv
  Samples: 601
  Primary method: linear_iiw
  Hot-spot range (uncorrected): 200.117 MPa
  Hot-spot range (corrected):   192.951 MPa
  Rainflow cycles: 48.5
  Miner damage D: 3.73912e-05
  Critical (D >= 1): no
```

| Quantity (synthetic demo) | Linear IIW | Quadratic IIW |
|---|---:|---:|
| Uncorrected hot-spot range | 200.117 MPa | 207.097 MPa |
| Corrected hot-spot range (`t=30 mm`, `t_ref=25 mm`, `n_t=0.2`) | 192.951 MPa | 199.682 MPa |
| Rainflow cycles (`thesis_four_point`) | 48.5 | 45.5 |
| Palmgren–Miner damage `D` | `3.73912 × 10⁻⁵` | `4.08611 × 10⁻⁵` |
| `D ≥ 1` | no | no |

<div align="center">
  <img src="docs/assets/scientific/02-extrapolated-histories.svg" alt="Synthetic demo: linear and quadratic extrapolated hot-spot stress histories and their sample-by-sample residual" width="900">
</div>

<sub>Generated from `datasets/synthetic/demo_stress_history.csv` (601 samples). Synthetic demonstration output; not FEA or experimental evidence.</sub>

The current demo files have the following SHA-256 digests, which are also recorded in the deterministic audit:

| File | SHA-256 |
|---|---|
| `examples/demo/assessment.json` | `0c248acc3fdd52e97be41bdd356354622179427d0a2ca7f951dba30c7aea9cdc` |
| `datasets/synthetic/demo_stress_history.csv` | `2cbb9a33ec8c5b81769cf38be265225ef6be22e89461c0f35edbf55c5998e285` |

After the run above, verify same-toolchain determinism by re-running and comparing the deterministic artifacts:

```powershell
function Get-Sha256([string]$Path) {
    if (-not (Test-Path $Path)) { throw "Missing artifact: $Path" }
    (Get-FileHash $Path -Algorithm SHA256).Hash
}

$beforeAudit  = Get-Sha256 reports\demo\audit_deterministic.json
$beforeResult = Get-Sha256 reports\demo\results.json

.\build\release\bin\hsa-uq-cli.exe run examples\demo\assessment.json --out reports\demo | Out-Null

"audit deterministic: $($beforeAudit -eq (Get-Sha256 reports\demo\audit_deterministic.json))"
"results deterministic: $($beforeResult -eq (Get-Sha256 reports\demo\results.json))"
```

Both comparisons evaluate to `True` on the documented toolchain with unchanged inputs. This is same-toolchain determinism; it is not a cross-platform byte-identity guarantee.

<details>
<summary><strong>Additional demonstration figures</strong></summary>

<br>

<div align="center">
  <img src="docs/assets/scientific/08-method-comparison.svg" alt="Comparison of uncorrected and corrected hot-spot stress range and Miner damage for linear and quadratic IIW methods" width="860">
  <br><br>
  <img src="docs/assets/scientific/05-reference-distance-sensitivity.svg" alt="Deterministic reference-distance sensitivity sweep for the synthetic demo, showing hot-spot stress range versus Miner damage" width="860">
</div>

<sub>Both figures are generated from the synthetic demo. The sensitivity plot shows deterministic position perturbations, not probabilistic uncertainty bounds.</sub>

</details>

## Evidence and verification

HSA-UQ distinguishes algorithm verification, software testing, synthetic demonstration, solver handoff, independent comparison, and experimental validation. These categories are not interchangeable.

| Evidence class | What it establishes | What it does **not** establish |
|---|---|---|
| Analytical verification (`AV1–AV10`, `X1–X2`) | Implemented equations reproduce the stated closed-form checks and edge behaviour | Independent correctness of the underlying fatigue model |
| Unit tests (52 GoogleTest cases) | Code-level invariants, validation paths, and regression coverage | Physical validity or design allowables |
| Generated QA campaign (210,022 scenarios) | Broad randomized and configuration-space exercise with zero recorded failures | Proof of correctness; these are campaign scenarios, not 210,022 unit tests |
| Synthetic demonstration | End-to-end pipeline behaviour on a known deterministic input | FEA or experimental fatigue evidence |
| Solver-derived handoff (2 refined cases) | Software handoff from Gmsh/CalculiX output to fatigue assessment | Mesh convergence or experimental validation |
| Independent comparison (py_fatigue) | An executed cross-implementation comparison; it found non-equivalence | Equivalence, or validation of either implementation |
| Experimental validation | — | **Not performed** |

### Executed evidence

| Check | Recorded result | Evidence location |
|---|---|---|
| CLI analytical verification | **12 passed, 0 failed** (`AV1–AV10`, `X1–X2`) | `hsa-uq-cli verify`; [`docs/VALIDATION_REPORT.md`](docs/VALIDATION_REPORT.md) |
| Unit tests | **52 cases / 12 suites**, all passing | `hsa-uq-unit-tests`; [`docs/VALIDATION_REPORT.md`](docs/VALIDATION_REPORT.md) |
| UI acceptance | **18 checks, 0 failures** | `hsa-uq-ui-acceptance`; [`docs/ui/redesign/ui-acceptance.txt`](docs/ui/redesign/ui-acceptance.txt) |
| Contrast checks | **50 checks per theme: 48 pass, 2 exempt, 0 failures** | [`docs/ui/redesign/contrast-report.txt`](docs/ui/redesign/contrast-report.txt) |
| QA campaign | **210,022 generated and executed scenarios; 16,852,640 assertions; 0 failures**; seed `0x0000485341554151`; runtime recorded in the summary | [`qa/results/summary.json`](qa/results/summary.json) |
| Soak testing | **14,516 iterations** plus **1,000 consecutive assessments**; 0 failures | [`docs/release-qa/10_CRASH_AND_SOAK_REPORT.md`](docs/release-qa/10_CRASH_AND_SOAK_REPORT.md) |
| Refined FEA handoff | **2 cases executed**; results below | [`docs/fea/FINAL_REPORT.md`](docs/fea/FINAL_REPORT.md) |
| Independent rainflow comparison | py_fatigue four-point found **non-equivalent** | [`docs/KNOWN_LIMITATIONS.md`](docs/KNOWN_LIMITATIONS.md) |
| Experimental fatigue validation | **Not performed** | — |

The contrast checks cover the documented UI colour tokens for text, component boundaries, and chart series. They are not a full WCAG conformance audit of every screen, interaction, or assistive-technology workflow.

### Performance measurements

On the documented development machine (Windows 11, MSYS2 UCRT64, GCC 16.2.0, Release), the audit report records approximately **1.3 s** for the 1,000,000-sample compute-only assessment and approximately **15 s** for HTML report generation, which serializes the full history. The thesis 5 s target applies to the compute pipeline, not to report generation.

These are local, single-run measurements with different scopes. They are not a cross-machine benchmark, and **no speedup percentage is claimed**. The repository also contains a separate performance stress-test executable; its benchmark-scope numbers are not directly comparable to the end-to-end assessment timings and are not used as a headline here. Parallelism is deliberately not used in the compute path because it would complicate deterministic audit and reproducibility.

## FEA integration

The refined FEA workflow is optional and external to the standard assessment path. It orchestrates Python, Gmsh 4.15.2, CalculiX `ccx_i8` 2.23, and the HSA-UQ CLI. It is not a bundled finite-element solver.

| Executed case | C3D20R elements | Hot-spot range | Rainflow cycles | Miner damage |
|---|---:|---:|---:|---:|
| Refined weld fillet | 14,190 | 246.831 MPa | 114.5 | `2.93886 × 10⁻⁴` |
| Refined, no fillet | 13,380 | 232.010 MPa | 114.5 | `2.44061 × 10⁻⁴` |

Both cases produced 570-sample fatigue histories and completed through the CLI `AssessmentService`.

**What these runs do not show:**

- The 570-sample histories are **synthetic proportional scalings** of one static FEA solution; they are not measured loading or thesis-prescribed experimental histories.
- The two geometry variants are **not a mesh-convergence study**. The twelve-run matrix remains incomplete, so no convergence order or GCI result is claimed.
- Stress is recovered from displacement gradients because the configured CalculiX stress output was not usable in this workflow. This is a software handoff demonstration, not independent validation of the local stress field.
- The built-in viewer is a rotatable wireframe. It does not render stress or displacement contours.
- The documented runs used `ccx_i8`; the Windows `ccx.exe` PaStiX backend has a separate compatibility issue with these quadratic elements.

See [`docs/FEA_REFINED_WORKFLOW.md`](docs/FEA_REFINED_WORKFLOW.md) for the workflow and [`docs/KNOWN_LIMITATIONS.md`](docs/KNOWN_LIMITATIONS.md) for the claim boundary.

## Reproducibility and audit

<div align="center">
  <img src="docs/assets/architecture/01-system-context.svg" alt="HSA-UQ system-context diagram showing the desktop application, CLI, Qt-independent hsa_core library, external Gmsh/CalculiX tools, and local outputs" width="900">
</div>

<sub>Source-grounded C4-style context view; an illustration, not a runtime trace.</sub>

`hsa_core` is a Qt-independent C++20 static library containing the domain mathematics, application orchestration, infrastructure, and report generation. Both the desktop application and the CLI link against it. Standard assessments run synchronously in-process; only the refined FEA workflow crosses process boundaries asynchronously.

<div align="center">
  <img src="docs/assets/architecture/17-runtime-sequences.svg" alt="Observed runtime paths: CLI and desktop run the assessment service in-process, while the refined FEA workflow uses asynchronous QProcess calls" width="900">
</div>

<sub>Observed call paths. The standard assessment is synchronous; the refined FEA path streams external process output asynchronously.</sub>

The audit design separates deterministic from volatile information:

| Record | Contains | Reproducibility |
|---|---|---|
| `audit_deterministic.json` | Configuration SHA-256, dataset SHA-256, schema version, sample count, deterministic result metadata | Byte-identical for identical inputs, paths, and toolchain |
| `audit_volatile.json` | Timestamp, hostname, OS, compiler, build type, hardware concurrency | Intentionally not reproducible |

Same inputs, paths, and toolchain produce byte-identical `results.json` and `audit_deterministic.json`; this was checked twice for the demo. Cross-platform and cross-compiler byte identity is **not guaranteed**, and a full cross-toolchain numerical tolerance has not been quantified. Use the same toolchain when byte-level audit identity matters.

Reports are generated from actual assessment data, not hard-coded examples. Plotly.js is vendored locally, so the HTML report opens without a CDN or network connection. The application does not provide direct PDF export; reports can be printed to PDF from a browser, and a Chrome-headless helper script ([`scripts/windows/report-to-pdf.ps1`](scripts/windows/report-to-pdf.ps1)) is also provided.

The Architecture Atlas documents the implemented software boundary with **20 source-linked diagrams** covering context, containers, dependency layers, domain subsystems, class views, runtime sequences, reporting/audit, testing, and data lifecycle. The diagrams are source-grounded illustrations, not timing measurements. See [`docs/architecture/README.md`](docs/architecture/README.md).

## Limitations and scope

| Limitation | Consequence |
|---|---|
| Deterministic sensitivity, not probabilistic UQ | No probability distributions, confidence intervals, or random-variable propagation |
| No experimental fatigue validation | The repository cannot claim predictive accuracy against measured fatigue life |
| Only IIW type-a hot spots on welded plates | Weld-root, effective-notch, multiaxial critical-plane, and other joint families are out of scope |
| Two refined FEA cases only | No mesh-convergence result, no GCI claim, and no complete twelve-run matrix |
| Stress recovery from displacement gradients | The FEA handoff is a demonstration, not independent local-stress validation |
| py_fatigue comparison found non-equivalence | Rainflow results are not interchangeable with that implementation without verification |
| Wireframe-only mesh viewer | No stress or displacement contours |
| Cross-toolchain determinism not guaranteed | Byte-identical audits require the same toolchain |
| UI contrast checks only | Not a full WCAG conformance or assistive-technology audit |
| No proprietary FEA import or universal code support | Inputs must follow the documented schema and CSV contract |

Additional deferred items include general-purpose FEA solving, weld-root assessment, effective notch stress, multiaxial critical-plane fatigue, proprietary solver result import, and probabilistic propagation through rainflow.

## Documentation

| Topic | Document |
|---|---|
| End-to-end GUI and CLI workflows | [`docs/USER_GUIDE.md`](docs/USER_GUIDE.md) |
| Build presets, toolchain, and conventions | [`docs/DEVELOPER_GUIDE.md`](docs/DEVELOPER_GUIDE.md) |
| System architecture and design rationale | [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) |
| 20-diagram architecture atlas | [`docs/architecture/README.md`](docs/architecture/README.md) |
| Equations and source mapping | [`docs/MATHEMATICAL_MODEL.md`](docs/MATHEMATICAL_MODEL.md) |
| Verification and validation boundary | [`docs/VALIDATION_REPORT.md`](docs/VALIDATION_REPORT.md) |
| Known limitations and caveats | [`docs/KNOWN_LIMITATIONS.md`](docs/KNOWN_LIMITATIONS.md) |
| Deterministic execution and checksums | [`docs/REPRODUCIBILITY.md`](docs/REPRODUCIBILITY.md) |
| Refined Gmsh/CalculiX workflow | [`docs/FEA_REFINED_WORKFLOW.md`](docs/FEA_REFINED_WORKFLOW.md) |
| Release QA campaign | [`docs/release-qa/00_RELEASE_QA_SUMMARY.md`](docs/release-qa/00_RELEASE_QA_SUMMARY.md) |
| Research references and standards basis | [`docs/RESEARCH_REFERENCES.md`](docs/RESEARCH_REFERENCES.md) |
| Thesis-to-code traceability | [`docs/THESIS_TRACEABILITY.md`](docs/THESIS_TRACEABILITY.md) |
| Design decisions and assumptions | [`docs/DECISIONS.md`](docs/DECISIONS.md) |
| French six-stage academic dossier | [`docs/projet/`](docs/projet/) |

The tracked thesis preview is [`thesis_preview.pdf`](thesis_preview.pdf). Standard text is referenced, not reproduced.

## Technology

| Layer | Technology |
|---|---|
| Core language | C++20 (`hsa_core` static library) |
| Desktop UI | Qt 6 Widgets and Svg, semantic theme tokens |
| Build | CMake 3.21+, Ninja, presets (`windows-release`, `core-only`, `benchmark`) |
| CLI and JSON | CLI11, `nlohmann/json`, JSON Schema v1.0 |
| Testing | GoogleTest, CTest, analytical verification cases |
| Reporting | Vendored Plotly.js 2.35.2, SHA-256 provenance, standalone HTML |
| External FEA | Gmsh and CalculiX `ccx_i8` (optional, orchestrated) |

Licensing: HSA-UQ is MIT-licensed. Qt is dynamically linked and used under its LGPL terms; Plotly.js and `nlohmann/json` are MIT; GoogleTest and CLI11 are BSD-3-Clause. No copyrighted standard text is reproduced in the application or documentation.

## Citation

If you use HSA-UQ in academic or engineering work, cite the repository and the accompanying thesis:

> Ben Othman, Youssef. *Numerical Sensitivity and Uncertainty Propagation in Finite-Element-Based Hot-Spot Stress Fatigue Assessment of Welded Structures*. Cycle Préparatoire Intégré 2, ISIMM, University of Monastir, 2025–2026.

No DOI has been assigned. The software version is `1.0.0`, the configuration schema version is `1.0`, and the documented rainflow convention is `thesis_four_point`.

```bibtex
@software{hsa_uq_2026,
  author       = {Ben Othman, Youssef},
  title        = {{HSA-UQ}: Deterministic Hot-Spot Fatigue Assessment and Sensitivity Framework},
  year         = {2026},
  version      = {1.0.0},
  url          = {https://github.com/YJoestar/HSA-UQ},
  note         = {Schema v1.0; thesis\_four\_point rainflow convention; no DOI assigned}
}
```

## License

Released under the **MIT License** — see [`LICENSE`](LICENSE).

The accompanying thesis preview (`thesis_preview.pdf`) remains the intellectual property of its author and is included for academic reference only. It is not covered by the MIT license.
