# Object Model

This is a selected, source-backed view of the main HSA-UQ types. It is not a
complete API listing. The diagrams use open triangles for inheritance and
diamonds for by-value/vector ownership where shown.

- [13-domain-class-model](../assets/architecture/13-domain-class-model.svg)
- [14-stress-class-model](../assets/architecture/14-stress-class-model.svg)
- [15-assessment-class-model](../assets/architecture/15-assessment-class-model.svg)
- [16-sensitivity-class-model](../assets/architecture/16-sensitivity-class-model.svg)

## Error and result values

`Result<T>` is a `std::variant<T, Error>` wrapper with `hasValue()`, `value()`,
`error()`, `valueOr()`, and `map()`. `Result<void>` is a success/failure
specialisation. `Error` carries an `ErrorCode` (`SchemaError`,
`ConfigurationError`, `UnsupportedJointError`, `InputDataError`,
`NumericalError`, `InternalError`), a message, and optional context.

Parsing, validation, sampling, extrapolation, rainflow, FEA execution, and
serialization return `Result` values rather than throwing across module
boundaries.

## Stress and extrapolation

| Type | Role |
|---|---|
| `StressDataset` | Owns sample time, named columns, and a provenance label. Exposes sample/column counts, ratios, `sampleAtRatio()`, and `addWeightedSamplesAtRatio()`. |
| `StressDataset::Column` | Column name, ratio-to-thickness coordinate, and stress values. |
| `StressSample` | One time value and its per-column stress vector. |
| `ReferencePoint` | One ratio/stress pair used by extrapolation. |
| `ExtrapolationWeights` | Method identifier, ratios, numeric weights, exact rational strings, normative display values, and whether the ratios are nominal. |
| `ExtrapolationResult` | Hot-spot stress, slope, method, reference points, and applied weights. |
| `ExtrapolationStrategy` | Abstract interface for `id()`, `displayName()`, `nominalRatios()`, `requiredPointCount()`, `computeWeights()`, and `extrapolate()`. |
| `LinearExtrapolation` | Concrete strategy for ratios `0.4, 1.0`. |
| `QuadraticExtrapolation` | Concrete strategy for ratios `0.4, 0.9, 1.4`. |
| `ThicknessCorrection` | Reference thickness, exponent, `appliesTo()`, `factor()`, and `correctStress()`. |

`makeExtrapolationStrategy()` maps the configured method identifier to a
concrete strategy. The pipeline composes these values rather than storing
global state.

## Rainflow, S-N, and damage

| Type | Role |
|---|---|
| `RainflowConvention` | `ThesisFourPoint` or `ConsecutiveHalfCycles`. |
| `CycleRecord` | One counted cycle with range, mean, weight, and full/half flag. |
| `CycleBin` | Aggregated range/mean, total cycles, and full/half counts. |
| `CycleHistogram` | Bins, records, total cycles, residual range, reversal count, and convention. |
| `RainflowCounter` | Converts samples/reversals into a `CycleHistogram` using the selected convention. |
| `SNParameters` | FAT class, slopes `m1`/`m2`, `N_C`, knee, cut-off, and CA/VA convention. |
| `SNCurve` | Validated parameters plus derived `C1`, `C2`, knee stress, cut-off stress, and `evaluate(range)`. |
| `SNLife` | Cycles to failure, damage per cycle, branch, and contribution flag. |
| `DamageContribution` | Per-bin range, mean, cycles, life, contribution, branch, and flag. |
| `DamageResult` | Total damage/cycles, cycles below cut-off, criticality flag, and per-bin contributions. |
| `MinerDamageCalculator` | Computes `DamageResult` from a histogram and S-N curve. |

## Pipeline result

`PipelineResult` is the value returned by the free function `runPipeline()`.
It retains the method, reference ratios, weights, uncorrected and corrected
hot-spot histories, extrema and range, thickness factor, reference stresses at
extrema, the cycle histogram, and the damage result. Keeping both histories and
the factor makes the correction inspectable in reports.

## Assessment result

| Type | Role |
|---|---|
| `MethodAssessment` | Method identifier plus its `PipelineResult`. |
| `MethodComparison` | Linear/quadratic hot-spot ranges, stress difference and relative difference, damage values, damage difference and relative difference, and availability. |
| `AssessmentResult` | Assessment/configuration identity, input paths and SHA-256 hashes, sample count, primary method, method list, robustness results, warnings, and software/build metadata. |
| `AssessmentService` | Validates and runs the configured methods and robustness studies, then assembles `AssessmentResult`. |

`AssessmentResult` has no mesh-study member. Mesh-study evidence is a separate
analysis result attached to the report/project input rather than embedded in
the assessment result.

## Sensitivity types

| Type | Role |
|---|---|
| `DistanceInterval` | Nominal/lower/upper reference distance and enabled flag. |
| `RobustnessOptions` | Samples per axis and corner-inclusion option. |
| `RobustnessSample` | Reference ratios, nominal/corner flags, stress extrema/range, damage, and total cycles. |
| `RobustnessResult` | Intervals, nominal sample, sampled values, damage/stress bounds, containment flags, violation magnitude, and warnings. |
| `RobustnessStudy` | Static `run()` that reruns the pipeline over enabled intervals. |
| `MeshLevel` | Name, characteristic size, hot-spot stress, and provenance. |
| `MeshStudyData` | Title, description, origin, solver metadata, and levels. |
| `MeshLevelComparison` | Relative changes and monotonicity for one level. |
| `GCIAnalysis` | Availability/reason, refinement ratio, apparent order, GCI values, extrapolated value, error, and warnings. |
| `MeshStudyResult` | Source data, comparisons, monotonicity, coarse-to-fine change, GCI, and notes. |
| `MeshStudyAnalyzer` | Static analysis and GCI functions. |

## Naming and semantics

- `corrected` means the thickness factor has been applied; `uncorrected`
  preserves the extrapolated hot-spot value before that factor.
- Exact rational strings are retained alongside numeric weights so display
  rounding does not erase the implemented coefficients.
- `DamageResult.critical` is a conventional design criticality index, not a
  physical failure prediction.
- Robustness samples are deterministic sweep points. They are not random
  variables, confidence intervals, or rigorous interval propagation.
- The mesh-study GCI path is gated by monotonicity and refinement-ratio checks;
  unavailable GCI carries a reason instead of a fabricated number.
