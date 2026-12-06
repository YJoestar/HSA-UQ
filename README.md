# HSA-UQ

<img src="docs/assets/illustrations/project-hero.svg" alt="HSA-UQ hero: welded structure with stress converging at the weld toe" width="260" align="right">

**Numerical sensitivity and uncertainty quantification for welded-structure hot-spot fatigue assessment**

HSA-UQ is a C++20 desktop and CLI scientific framework for processing structural hot-spot stress histories, applying IIW-style extrapolation, rainflow cycle counting, S-N fatigue evaluation, thickness correction, Miner damage accumulation, and deterministic sensitivity studies.

> HSA-UQ is a numerical assessment framework, not a general-purpose finite-element solver. Gmsh and CalculiX are external components; HSA-UQ consumes and processes engineering stress data.

---

## Engineering contribution

### Problem

Structural fatigue assessment of welded joints depends on a stress value measured and extrapolated outside the physical finite-element model. That value is sensitive to geometry, mesh density, weld representation, extrapolation reference points and cycle-processing conventions.

A fatigue assessment can therefore produce different damage estimates even when the underlying stress history and material parameters are nominally identical. Commercial workflows may separate mesh generation, stress extraction, rainflow counting and reporting between tools, making the assumptions and provenance difficult to inspect.

### Idea

HSA-UQ separates the numerical assessment pipeline from external finite-element solving. Gmsh generates geometry and meshes; CalculiX solves the mechanical model; HSA-UQ validates exported stress data and makes the subsequent engineering transformations reproducible and auditable.

The project treats sensitivity as a sequence of explicit methodological choices rather than as unbounded physical uncertainty:

- extrapolation method,
- extrapolation reference coordinates,
- rainflow convention,
- S-N curve branch,
- thickness correction,
- reference-distance interval,
- mesh-density representation.

### Solution

HSA-UQ implements the complete post-processing and fatigue pipeline as a C++20 domain core:

| Stage | Engineering operation | Result |
|---|---|---|
| 1 · Input | Parse and validate the exported stress history and assessment configuration | Validated, traceable input |
| 2 · Hot-spot | Apply the selected IIW linear or quadratic extrapolation at every time sample | Structural hot-spot stress history |
| 3 · Fatigue | Count cycles using the declared rainflow convention; evaluate the configured S-N curve | Cycle histogram and fatigue lives |
| 4 · Assessment | Apply thickness correction and accumulate Palmgren–Miner damage | Damage result and criticality index |
| 5 · Sensitivity | Vary supported reference distances and compare configured analysis cases | Deterministic sensitivity results |
| 6 · Evidence | Serialize configuration, checksums and audit records; generate the report | Reproducible JSON and offline HTML |

The extrapolated history is evaluated at every stress sample. For reference-point stresses $\sigma_j(t_i)$ and computed weights $w_j$, the general form is:

**General extrapolation:** $\displaystyle \sigma_{\mathrm{hs}}(t_i) = \sum_{j=1}^{n_p} w_j(r_j)\sigma_j(t_i), \qquad \sum_{j=1}^{n_p} w_j = 1$

**Linear IIW type-a:**

$\displaystyle \sigma_{\mathrm{hs}}(t_i) = \frac{5}{3}\sigma_{0.4t}(t_i) - \frac{2}{3}\sigma_{1.0t}(t_i)$

**Quadratic scheme:**

$\displaystyle \sigma_{\mathrm{hs}}(t_i) = \frac{63}{25}\sigma_{0.4t}(t_i) - \frac{56}{25}\sigma_{0.9t}(t_i) + \frac{18}{25}\sigma_{1.4t}(t_i)$

**Palmgren–Miner damage:**

$\displaystyle D = \sum_k \frac{n_k}{N_k}, \qquad n_k = c_k \cdot w_k, \qquad N_k = N(\Delta\sigma_k)$

Here, $c_k$ is the raw cycle count and $w_k$ is $1.0$ for a full cycle or $0.5$ for a residual half cycle in the documented `thesis_four_point` convention.

### Original contribution

HSA-UQ does not claim to originate the IIW extrapolation formulas, rainflow method or Palmgren–Miner rule. Its research-oriented contribution is the integration of those steps into a reproducible, auditable software boundary:

| Contribution | Practical implementation |
|---|---|
| Method preservation | Exact rational extrapolation coefficients are retained by the numerical core. |
| Convention transparency | The selected rainflow procedure is named and serialized instead of being hidden behind a generic implementation label. |
| Data provenance | Dataset/configuration SHA-256 checksums and deterministic plus volatile audit records accompany assessment outputs. |
| Sensitivity structure | Mesh, weld representation, extrapolation method and reference-distance intervals are represented as explicit experimental factors. |
| Layer separation | The domain engine has no Qt dependency and can be tested independently of the desktop interface. |
| Self-contained reporting | Scientific results, configuration and charts can be exported to an offline HTML report. |
| Failure honesty | Synthetic and pending FEA cases are identified explicitly; no synthetic data is labelled as solver-derived evidence. |

This contribution is primarily software and methodological reproducibility, not a new fatigue-life theory or an experimental engineering validation.

---

## Engineering workflow

### Reference-distance concept

<img src="docs/assets/illustrations/welded-joint-concept.svg" alt="Welded joint showing IIW type-a reference distances 0.4t, 0.9t, 1.0t, 1.4t relative to plate thickness t and the weld toe" width="520" align="right">

The IIW type-a hot-spot stress is recovered by sampling the stress at reference positions
normalized to the plate thickness $t$ (0.4t, 1.0t for linear; 0.4t, 0.9t, 1.4t for quadratic)
and extrapolating back to the weld toe ($x = 0$). The figure is a conceptual engineering
illustration, not an FEA result.

### System context

<img src="docs/assets/architecture/01-system-context.svg" alt="HSA-UQ system context: desktop/CLI assessment framework with Gmsh and CalculiX as external tools" width="700">

*Figure 1. System context. HSA-UQ is a desktop/CLI assessment framework; Gmsh and CalculiX are external tools.*

The system context separates executable targets from external tools and local engineering files:

| Boundary | Responsibility |
|---|---|
| `hsa-uq-desktop` | Qt 6 interface, standard assessments, and refined FEA workflow |
| `hsa-uq-cli` | Command-line validation, assessment, and FEA-study operations |
| `hsa_core` | Static library shared by desktop and CLI; contains domain, application, infrastructure, and reporting sources |
| Gmsh / CalculiX | External mesher and finite-element solver launched by the Python FEA workflow |
| Local files | Configuration, stress histories, solver decks/results, and reports |

`hsa_core` is one build target, not a collection of separate runtime services.

<img src="docs/assets/architecture/02-application-containers.svg" alt="Build targets and runtime processes: hsa-uq-desktop, hsa-uq-cli, hsa_core library, external Gmsh/CalculiX" width="700">

*Figure 2. Build targets and runtime processes. Only the refined FEA path crosses into external Gmsh/CalculiX processes; the standard assessment stays in-process.*

See the [architecture catalog](docs/architecture/README.md) for source-linked context, process, data-lineage, and class diagrams.

### Stress-history processing

<img src="docs/assets/architecture/05-stress-processing.svg" alt="Stress-history processing pipeline: sample reference positions, weighted extrapolation, thickness correction" width="700">

*Figure 3. Stress-history processing inside `runPipeline()`: sample the configured reference positions, apply the exact weighted extrapolation, then apply the thickness factor. Each stage returns `Result<T, Error>`.*

1. Gmsh generates an external mesh.
2. CalculiX solves the external finite-element model.
3. A stress history or nodal field is exported and validated.
4. HSA-UQ applies reference-point extrapolation.
5. HSA-UQ applies rainflow counting and S-N evaluation.
6. Thickness correction and Miner damage are calculated.
7. Sensitivity, robustness, audit and report outputs are generated.

<img src="docs/assets/architecture/06-fatigue-engine.svg" alt="Fatigue chain: corrected history, rainflow counting, S-N curve, Miner damage" width="700">

*Figure 4. Fatigue chain from a corrected hot-spot history to cycle bins, S-N lives, and per-bin Miner damage. Full cycles carry weight 1.0 and residual half cycles 0.5 in the documented `thesis_four_point` convention.*

---

## Scientific methodology

### IIW reference-distance extrapolation

The weld-toe stress is not taken directly from the finite-element model; it is extrapolated from reference points away from the singularity. Linear uses positions 0.4t and 1.0t; quadratic uses 0.4t, 0.9t and 1.4t. Exact rational weights are retained (never rounded for computation).

<img src="docs/assets/illustrations/hotspot-extrapolation-concept.svg" alt="Linear versus quadratic hot-spot extrapolation to the weld toe" width="560" align="right">

*Figure 5. Linear versus quadratic extrapolation to the weld toe (x/t = 0). Illustrative mathematical example — not solver-derived data.*

### Rainflow counting

The `thesis_four_point` convention follows the thesis Appendix A procedure: plateau compression, four-point comparisons, pair removal, full-cycle weight 1.0, and residual half-cycle weight 0.5. It is not described as identical to every implementation labelled ASTM or Amzallag rainflow.

### S-N curve

The configured IIW FAT-class curve has a primary slope $m_1$ and a secondary VA slope $m_2$, with a derived knee stress $\Delta\sigma_D$ and cut-off stress $\Delta\sigma_L$. Ranges below the cut-off contribute no damage.

<img src="docs/assets/scientific/06-configured-sn-curve.svg" alt="Configured variable-amplitude IIW FAT-class S-N curve" width="520">

*Figure 6. Configured variable-amplitude IIW FAT-class S-N curve with primary and secondary branches, knee and cut-off.*

### Damage accumulation

A total $D \ge 1$ is reported as a conventional criticality design index. It is not presented as a universal physical failure threshold.

Reference-distance robustness results are deterministic sensitivity bounds, not rigorous interval propagation or a physical uncertainty model.

---

## UI screenshots

| Overview | Assessment results |
|---|---|
| ![HSA-UQ overview with synthetic demonstration project](docs/assets/screenshots/application-overview.png) | ![HSA-UQ results page with synthetic demonstration results](docs/assets/screenshots/results-light.png) |

These are legacy screenshots of the bundled synthetic demonstration; they may not reflect the current UI controls and do not show the refined FEA monitor or mesh viewer. They are illustrative software outputs, not experimental fatigue evidence or CalculiX validation. **Preserved unchanged.**

---

## Why HSA-UQ?

Structural fatigue assessment often depends on stress values recovered near weld toes. The result can vary with:

- The reference points used for extrapolation.
- Linear or quadratic interpolation methodology.
- Rainflow counting convention.
- Mesh density and weld representation.
- Plate thickness correction.
- Sensitivity to input and reference-distance uncertainty.

HSA-UQ makes these choices explicit, validates inputs, applies a documented calculation pipeline, and records provenance and audit checksums.

---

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
| Refined Gmsh/CalculiX workflow | Implemented and exercised | Two refined geometry variants solved and their generated CSVs assessed by `AssessmentService`; full twelve-run matrix remains incomplete |
| Live refined-run monitoring | Implemented | GUI uses asynchronous `QProcess` output and completion/error handling |
| 3D mesh visualization | Implemented, wireframe only | Built-in Qt viewer; no VTK dependency or stress-contour display |

---

## Analysis workflow: runtime paths

<img src="docs/assets/architecture/17-runtime-sequences.svg" alt="Observed runtime paths: CLI and desktop share the C++ core in-process; refined FEA is asynchronous via QProcess" width="700">

*Figure 7. Observed runtime paths. CLI and desktop assessments share the C++ core; the refined FEA path alone is asynchronous and crosses external process boundaries.*

The standard GUI assessment calls `AssessmentService` in-process and synchronously. The separate refined FEA workflow runs in a monitored `QProcess`, so meshing and solving do not block the GUI event loop.

<img src="docs/assets/architecture/20-data-lifecycle.svg" alt="Data lifecycle: bundled/demo and refined-FEA routes converge on AssessmentService" width="700">

*Figure 8. The file-based and refined-FEA routes converge on the same C++ `AssessmentService` and produce serialized results, audit records, and reports. Arrows are data handoffs, not timing.*

---

## Scientific results

The scientific figures are generated from versioned inputs and the built CLI. Each figure labels its source and whether the evidence is synthetic, solver-derived, or recorded software performance. They are not experimental fatigue validation.

| Synthetic reference histories | Extrapolated hot-spot histories |
|---|---|
| ![Sampled reference-point histories](docs/assets/scientific/01-hotspot-reference-distances.svg) | ![Linear and quadratic extrapolated histories](docs/assets/scientific/02-extrapolated-histories.svg) |
| **Figure 9.** Four sampled reference-point histories from the bundled 601-sample synthetic CSV. | **Figure 10.** Linear and quadratic hot-spot histories computed with the implemented exact weights, plus their difference. Thickness correction is not applied in this view. |

| Rainflow cycle bins | Non-zero Miner contributions |
|---|---|
| ![Rainflow cycle bins for both methods](docs/assets/scientific/03-rainflow-bins.svg) | ![Per-bin Miner damage contributions](docs/assets/scientific/04-miner-contributions.svg) |
| **Figure 11.** CLI-derived cycle bins for the linear and quadratic demonstration assessments using `thesis_four_point`. | **Figure 12.** Per-bin Palmgren–Miner contributions. Ranges below the configured cut-off add no damage; `D >= 1` is a design criticality index, not a physical failure threshold. |

| Reference-distance sensitivity | Recorded before/after performance |
|---|---|
| ![Deterministic reference-distance sensitivity](docs/assets/scientific/05-reference-distance-sensitivity.svg) | ![Measured before/after performance](docs/assets/scientific/10-performance-comparison.svg) |
| **Figure 13.** Deterministic reference-distance sweeps for both methods; diamonds mark nominal settings. These are not probabilities or rigorous uncertainty bounds. | **Figure 14.** Recorded wall-clock time and throughput before/after the documented pipeline optimizations. Single software benchmark runs on the recorded machine, not FEA or fatigue evidence. |

The [scientific plot catalog](docs/visualization/SCIENTIFIC_PLOTS.md) also documents the configured S-N curve, the two refined-FEA cases, and the linear/quadratic method comparison. A mesh-sensitivity figure is intentionally absent because the repository contains two geometry variants, not a verified mesh-refinement sequence.

---

## Software architecture

<img src="docs/assets/architecture/03-dependency-layers.svg" alt="Compile-time dependency layers inside hsa_core: presentation, application, domain, infrastructure, reporting" width="700">

*Figure 9. Compile-time organization inside the single `hsa_core` target. The domain area has no Qt dependency; desktop and CLI link the same library.*

The CMake target `hsa_core` is Qt-independent and links into both applications. Its source areas are:

- `src/domain/` — extrapolation, rainflow, S-N curves, thickness, damage and robustness.
- `src/application/` — assessment orchestration and repositories.
- `src/infrastructure/` — JSON, CSV, SHA-256, audit and report infrastructure.
- `src/reporting/` — standalone offline HTML report generation.
- `src/cli/` — CLI11 command interface.
- `src/gui/` — Qt 6 desktop presentation and theming.

See [Architecture](docs/ARCHITECTURE.md), [Developer Guide](docs/DEVELOPER_GUIDE.md), and the [architecture catalog](docs/architecture/README.md).

---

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

---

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
.\build\release\bin\hsa-uq-cli.exe verify
.\build\release\bin\hsa-uq-cli.exe fea status
```

For a guided terminal workflow, launch the interactive menu:

```powershell
.\build\release\bin\hsa-uq-cli.exe --interactive
```

Core-only builds are available through the `core-only` CMake preset and do not require Qt:

```powershell
cmake --preset core-only
cmake --build build/core --config Release --parallel
```

Prerequisites for the Windows build are CMake, a C++20 compiler, Qt 6, GoogleTest and CLI11. Gmsh and CalculiX are optional runtime tools for FEA workflows.

---

## Example

The bundled demo is synthetic and can be validated with:

```powershell
.\build\release\bin\hsa-uq-cli.exe validate examples\demo\assessment.json
.\build\release\bin\hsa-uq-cli.exe run examples\demo\assessment.json --out reports\demo
```

This produces an assessment JSON, standalone HTML report, configuration record and deterministic/volatile audit data when executed with the expected repository resources.

---

## Reports

Reports are self-contained HTML documents. Plotly.js is bundled locally, so the report does not require a CDN. The report includes:

- Extrapolated stress history.
- Rainflow cycle histogram.
- S-N and damage summary.
- Robustness and reference-distance results.
- Configuration and provenance metadata.

---

## Testing and verification

```powershell
ctest --test-dir build/release --output-on-failure
```

The unit suite covers extrapolation, rainflow, S-N curves, Miner damage, thickness correction, stress histories, robustness, configuration, serialization and infrastructure behavior. Analytical verifications AV1–AV10 are implemented.

The project distinguishes:

- **Verification:** checking correct implementation of documented algorithms.
- **Validation:** demonstrating that the physical model agrees with experimental or independent reference evidence.
- **Synthetic demonstration:** exercising software behavior without scientific validation claims.

---

## Dossier du projet — Les six étapes

Le dossier académique en français est disponible dans [docs/projet/](docs/projet/):

- [Étape 1 — Étude des besoins](docs/projet/01-etude-des-besoins.md)
- [Étape 2 — Analyse fonctionnelle](docs/projet/02-analyse-fonctionnelle.md)
- [Étape 3 — Conception orientée objet](docs/projet/03-conception-orientee-objet.md)
- [Étape 4 — Implémentation en C++](docs/projet/04-implementation-cpp.md)
- [Étape 5 — Tests et validation](docs/projet/05-tests-et-validation.md)
- [Étape 6 — Documentation et présentation](docs/projet/06-documentation-et-presentation.md)
- [Guide de démonstration](docs/projet/guide-demonstration.md)

The implementation evidence, requirement matrix and defect register are in [docs/engineering/](docs/engineering/).

---

## FEA status

Gmsh and CalculiX integration exists as external-tool orchestration and result processing. It is not a general-purpose FEM implementation inside HSA-UQ.

<img src="docs/assets/architecture/12-fea-integration-architecture.svg" alt="Refined FEA-to-fatigue integration: FEAPage, Python pipeline, Gmsh, CalculiX, CLI" width="700">

*Figure 10. Refined FEA-to-fatigue integration. `FEAPage` starts Python through `QProcess`; Python drives Gmsh/CalculiX, generates the fatigue CSV/config, and invokes the CLI. The generated 570-sample history is a synthetic proportional scaling, not measured loading.*

Current evidence:

- Gmsh 4.15.2 and CalculiX `ccx_i8` 2.23 were used for the documented refined cases.
- Refined fillet and no-fillet meshes solved and produced stress histories; the generated 570-sample CSVs were run through the C++ `AssessmentService`.
- Their fatigue histories are synthetic proportional scalings of one static FEA solution, not measured loading.
- The two geometry variants are not a mesh-convergence study; the full twelve-run matrix remains incomplete.
- The Qt viewer displays the C3D20R mesh wireframe only, not stress contours.
- The GUI's refined workflow streams process output asynchronously; the normal in-process GUI assessment remains synchronous.

See [Refined FEA Workflow](docs/FEA_REFINED_WORKFLOW.md), [Known Limitations](docs/KNOWN_LIMITATIONS.md), and [Project Status](PROJECT_STATUS.md).

---

## Documentation

| Document | Purpose |
|---|---|
| [Architecture](docs/ARCHITECTURE.md) | Layering and dependency structure |
| [Architecture catalog](docs/architecture/README.md) | Numbered source-grounded diagrams |
| [Scientific plot catalog](docs/visualization/SCIENTIFIC_PLOTS.md) | Numbered evidence-labelled figures and regeneration |
| [Data provenance](docs/visualization/DATA_PROVENANCE.md) | Inputs, hashes, assumptions, and limitations |
| [Mathematical Model](docs/MATHEMATICAL_MODEL.md) | Implemented equations |
| [User Guide](docs/USER_GUIDE.md) | GUI and CLI usage |
| [Developer Guide](docs/DEVELOPER_GUIDE.md) | Build and development |
| [Validation Report](docs/VALIDATION_REPORT.md) | Verification scope and limits |
| [Known Limitations](docs/KNOWN_LIMITATIONS.md) | Verified, partial and deferred capabilities |
| [Engineering Audit](docs/engineering/FINAL_AUDIT.md) | Engineering quality review |
| [Visual redesign audit](docs/audit/README_AND_ASSET_AUDIT.md) | README and visual asset audit (this redesign) |
| [Visual data provenance](docs/audit/DATA_PROVENANCE.md) | Provenance of every generated visual |

---

## License

MIT. See [LICENSE](LICENSE).

The accompanying `thesis_preview.pdf` remains the intellectual property of its author and is included for reference only.

---

## Citation

If this repository is used in academic work, cite the accompanying thesis `thesis_preview.pdf` and record the HSA-UQ schema version and `thesis_four_point` rainflow convention used in the assessment.
