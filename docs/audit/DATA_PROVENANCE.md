# Data Provenance — Generated Visual Assets

Every generated visual in this package is classified and traceable to its source.

## Classification categories

| Category | Meaning |
|---|---|
| `REAL_SOLVER_DATA` | Values from CalculiX/Gmsh solver output processed by HSA-UQ |
| `REAL_PROJECT_TEST_DATA` | Values from the built HSA-UQ CLI on repository datasets |
| `SYNTHETIC_ILLUSTRATIVE_DATA` | Illustrative mathematical values, explicitly labelled |
| `CONCEPTUAL_SCHEMATIC` | Non-data engineering illustration |
| `EXTERNAL_LICENSED_IMAGE` | Preserved screenshot or logo (not regenerated) |

## Asset-by-asset provenance

### Architecture diagrams (editable source: `docs/visual-sources/architecture/generate_architecture.py`)

| Asset | Classification | Source data / basis |
|---|---|---|
| `docs/assets/architecture/system-context.svg` | CONCEPTUAL_SCHEMATIC | CMakeLists.txt targets, src/gui, src/cli, fea/pipeline.py |
| `docs/assets/architecture/application-containers.svg` | CONCEPTUAL_SCHEMATIC | CMakeLists.txt build targets and runtime process structure |
| `docs/assets/architecture/dependency-layers.svg` | CONCEPTUAL_SCHEMATIC | CMakeLists.txt source areas (`src/domain`, `application`, `infrastructure`, `reporting`) |
| `docs/assets/architecture/stress-processing.svg` | CONCEPTUAL_SCHEMATIC | `src/domain/pipeline.cpp`, `extrapolation.cpp`, `rainflow.cpp` |
| `docs/assets/architecture/fatigue-engine.svg` | CONCEPTUAL_SCHEMATIC | `src/domain/sn_curve.cpp`, `damage.cpp`, `rainflow.cpp` |
| `docs/assets/architecture/fea-integration.svg` | CONCEPTUAL_SCHEMATIC | `src/infrastructure/fea_execution_service.cpp`, `src/gui/pages.cpp` |
| `docs/assets/architecture/runtime-sequences.svg` | CONCEPTUAL_SCHEMATIC | CLI vs desktop vs refined FEA runtime paths (CMake + source) |
| `docs/assets/architecture/data-lifecycle.svg` | CONCEPTUAL_SCHEMATIC | File-based and refined-FEA routes converging on AssessmentService |

### Scientific plots (editable source: `docs/visual-sources/scientific/generate_scientific_plots.py`)

| Asset | Classification | Source |
|---|---|---|
| `docs/assets/scientific/01-hotspot-reference-distances.svg` | REAL_PROJECT_TEST_DATA | `datasets/synthetic/demo_stress_history.csv` (SHA-256 `2cbb9a33...`), 601 samples, synthetic field |
| `docs/assets/scientific/02-extrapolated-histories.svg` | REAL_PROJECT_TEST_DATA | Computed from CSV with implemented exact weights (5/3, −2/3; 63/25, −56/25, 18/25) |
| `docs/assets/scientific/03-rainflow-bins.svg` | REAL_PROJECT_TEST_DATA | CLI `AssessmentService` results, `thesis_four_point` convention |
| `docs/assets/scientific/04-miner-contributions.svg` | REAL_PROJECT_TEST_DATA | CLI per-bin damage, `D = Σ n_k/N_k` |
| `docs/assets/scientific/05-reference-distance-sensitivity.svg` | REAL_PROJECT_TEST_DATA | CLI robustness output; deterministic samples, nominal marked |
| `docs/assets/scientific/06-configured-sn-curve.svg` | REAL_PROJECT_TEST_DATA | `examples/demo/assessment.json` S-N parameters (FAT=90, m1=3, m2=5, NC=2e6, Nknee=1e7, Ncut=1e8) |
| `docs/assets/scientific/07-refined-fea-cases.svg` | REAL_SOLVER_DATA | `docs/visualization/source/refined_fea_assessment.json` (Gmsh→CalculiX→570-sample CSV→CLI); two geometry variants, synthetic load history |
| `docs/assets/scientific/08-method-comparison.svg` | REAL_PROJECT_TEST_DATA | CLI linear vs quadratic comparison on the synthetic demo |
| `docs/assets/scientific/10-performance-comparison.svg` | REAL_PROJECT_TEST_DATA | `docs/engineering/PERFORMANCE_RESULTS.md` (recorded before/after benchmark) |

### Conceptual illustrations (editable source: hand-authored SVG)

| Asset | Classification | Basis |
|---|---|---|
| `docs/assets/illustrations/welded-joint-concept.svg` | CONCEPTUAL_SCHEMATIC | IIW type-a reference positions (0.4t, 1.0t linear; 0.4t, 0.9t, 1.4t quadratic) |
| `docs/assets/illustrations/hotspot-extrapolation-concept.svg` | SYNTHETIC_ILLUSTRATIVE_DATA | Illustrative stress values; extrapolation math only, labelled "not solver-derived" |
| `docs/assets/illustrations/project-hero.svg` | CONCEPTUAL_SCHEMATIC | Stylized welded structure; no data |

## Preserved screenshots (EXTERNAL_LICENSED_IMAGE — byte-for-byte)

| Path | Classification | Note |
|---|---|---|
| `docs/assets/screenshots/application-overview.png` | EXTERNAL_LICENSED_IMAGE | Preserved unchanged; legacy synthetic demonstration screenshot |
| `docs/assets/screenshots/results-light.png` | EXTERNAL_LICENSED_IMAGE | Preserved unchanged; legacy synthetic demonstration screenshot |
| `docs/assets/logo/hsa-uq-mark.svg` | EXTERNAL_LICENSED_IMAGE | Preserved unchanged; application mark |

## Scientific honesty

- No FEA stress contours are fabricated.
- No mesh-convergence curve exists (figure 09 is intentionally absent; the repository has two
  geometry variants, not a verified refinement sequence).
- Synthetic illustrative values (hotspot-extrapolation-concept.svg) are explicitly labelled.
- `D ≥ 1` is described as a design criticality index, not a physical failure threshold.

## Reproduction

Run from the repository root:

```powershell
# Architecture diagrams
python docs/visual-sources/architecture/generate_architecture.py docs/assets/architecture

# Scientific plots (requires a built hsa-uq-cli)
python docs/visual-sources/scientific/generate_scientific_plots.py --cli build/release/bin/hsa-uq-cli.exe
```

The architecture generator is pure Python (no runtime dependencies). The scientific plot
generator requires `matplotlib` and `numpy` (pinned in `docs/visualization/requirements.txt`).
