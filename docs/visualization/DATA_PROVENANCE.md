# Visualization Data Provenance

## Bundled synthetic assessment

The four sampled histories and the CLI-derived fatigue figures use:

- Input history: [`datasets/synthetic/demo_stress_history.csv`](../../datasets/synthetic/demo_stress_history.csv)
- Configuration: [`examples/demo/assessment.json`](../../examples/demo/assessment.json)
- Assessment implementation: `hsa-uq-cli run`, which calls the C++ `AssessmentService`
- Rainflow convention: `thesis_four_point`
- Origin recorded in the configuration: `synthetic`

The generator verifies these exact input hashes before plotting:

| Input | SHA-256 |
|---|---|
| `datasets/synthetic/demo_stress_history.csv` | `2cbb9a33ec8c5b81769cf38be265225ef6be22e89461c0f35edbf55c5998e285` |
| `examples/demo/assessment.json` | `0c248acc3fdd52e97be41bdd356354622179427d0a2ca7f951dba30c7aea9cdc` |

The dataset contains 601 time samples and is an analytical synthetic field.
It is not a finite-element result and is not experimental evidence. The
generator computes the linear and quadratic extrapolated histories from the
CSV using the documented exact weights, then obtains the cycle histogram,
damage contributions and deterministic robustness samples from the CLI
`results.json`. It does not reimplement rainflow counting or Miner damage in
Python.

The plotted demonstration result is approximately 192.951 MPa corrected
hot-spot range, 48.5 rainflow cycles and Miner damage `3.73912e-05`. Its
reference-distance sensitivity points are deterministic samples, not a
probability distribution, confidence interval or rigorous uncertainty bound.

## Variable-amplitude S-N curve

The configured VA plot uses FAT = 90 MPa, `m1 = 3`, `m2 = 5`,
`N_C = 2×10^6`, `N_knee = 10^7`, and `N_cut = 10^8`, from
[`assessment.json`](../../examples/demo/assessment.json). The implementation
derives:

```text
C1        = FAT^m1 · N_C
ΔσD       = FAT · (N_C / N_knee)^(1/m1)
C2        = ΔσD^m2 · N_knee
ΔσL       = ΔσD · (N_knee / N_cut)^(1/m2)
```

For variable-amplitude loading, ranges `Δσ ≥ ΔσD` use the primary slope `m1`;
`ΔσL ≤ Δσ < ΔσD` use the secondary slope `m2`. Ranges below `ΔσL` contribute
no damage. This VA cut-off behavior is implemented in
[`sn_curve.cpp`](../../src/domain/sn_curve.cpp); the plot is a visualization
of those configured equations, not an independent fatigue standard
implementation.

## Refined FEA assessment snapshot

[`source/refined_fea_assessment.json`](source/refined_fea_assessment.json)
records the two completed refined cases used by the comparison figure. The
meshes use 0.5 mm local sizing near the weld toe and 1.0 mm in the far field.
The recorded chain is Gmsh 4.15.2 → CalculiX `ccx_i8` 2.23 → generated
570-sample CSV → HSA-UQ CLI `AssessmentService`.

The 570-sample histories were created by proportionally scaling one static FEA
solution. They are demonstration loading, not measured or thesis-prescribed
loading. The two rows compare weld geometry variants; they are not a
mesh-convergence sequence. The complete twelve-run experiment remains
incomplete. Consequently, the figure must not be interpreted as experimental
fatigue-life validation or as evidence that the full mesh study has converged.

The snapshot contains only the values required for this plot. Raw solver decks,
field files and generated CSVs are not embedded in the visualization source.

## Method comparison and performance figures

The numbered suite adds two evidence categories:

- **Method comparison (`08`)**: corrected and uncorrected hot-spot ranges and
  Miner damage for the linear and quadratic synthetic demonstration, read from
  the CLI `comparison` object and method results. The plotted difference is the
  computed demonstration difference, not a tolerance or design allowance.
- **Performance comparison (`10`)**: before/after wall-clock time and throughput
  parsed from
  [`docs/engineering/PERFORMANCE_RESULTS.md`](../engineering/PERFORMANCE_RESULTS.md),
  with environment and method recorded in
  [`PERFORMANCE_BASELINE.md`](../engineering/PERFORMANCE_BASELINE.md). These are
  single software benchmark runs, not fatigue or FEA evidence. Timing variance
  dominates the 100-sample case.

## Mesh-sensitivity evidence gap

No mesh-sensitivity curve (`09`) is generated. A defensible convergence plot
needs a consistent sequence of refinement levels and an interpretable trend. The
recorded FEA work contains two refined geometry variants (fillet and no-fillet),
not a verified refinement sequence, and the full twelve-run matrix is
incomplete. The absence is intentional; no synthetic convergence points are
invented.

## Regeneration and review

The plotting source is
[`source/generate_scientific_plots.py`](source/generate_scientific_plots.py);
the numbered portfolio suite is
[`source/generate_scientific_suite.py`](source/generate_scientific_suite.py).
Its only runtime dependency is pinned in [`requirements.txt`](requirements.txt).
The scripts run the demo through the built CLI in a temporary directory, so
the committed SVGs do not depend on an untracked report or on a machine-local
FEA output directory.
