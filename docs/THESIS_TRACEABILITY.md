# HSA-UQ — Thesis Traceability Matrix

Maps each research objective, functional requirement and acceptance criterion from
`thesis_preview.pdf` to its implementation component and its test.

Legend:
- [C] component implemented
- [T] test implemented and executed
- [P] pending / not executed

## Chapter 4 — Standards and Engineering Methodology

| Thesis item | Requirement | Implementation | Test | Status |
|-------------|-------------|----------------|------|--------|
| IIW type "a" hot spots | Supported joint family | `GeometryInfo.hot_spot_type == "a"`; validation rejects other types | Configuration validation tests | [C][T] |
| IIW linear extrapolation | §5.1 weights 5/3, −2/3 | `LinearExtrapolation::computeWeights` | AV3, AV1 | [C][T] |
| IIW quadratic extrapolation | §5.2 weights 63/25, −56/25, 18/25 | `QuadraticExtrapolation::computeWeights` | AV4, AV2 | [C][T] |
| ASTM E1049 rainflow | Documented convention | `RainflowConvention::ThesisFourPoint` | AV5 (Appendix A) | [C][T] |
| IIW FAT-class S-N | FAT=90, m1=3, m2=5, NC=2e6 | `SNCurve` | AV6, AV7, AV8 | [C][T] |
| CA / VA conventions | Separate branches | `FatigueConvention::ConstantAmplitude` / `VariableAmplitude` | SNCurve branches test | [C][T] |
| IIW thickness correction | σ·(tref/t)^nt, t>tref | `ThicknessCorrection::correctStress` | AV10 | [C][T] |
| Palmgren–Miner damage | D = Σ n/N | `MinerDamageCalculator::compute` | AV9, critical-at-unity | [C][T] |
| Deterministic sensitivity | Reference-distance study | `RobustnessStudy::run` | Robustness.RejectsInvalidIntervals | [C][T] |
| Mesh sensitivity | GCI where applicable | `MeshStudyAnalyzer`, `GCIAnalysis` | Mesh study unit tests | [C][T] |
| Reproducible benchmark | Audit + hashes | SHA-256, deterministic audit | Serialization/audit tests | [C][T] |

## Chapter 5 — Mathematical Formulation

| Equation | Requirement | Implementation | Test | Status |
|----------|-------------|----------------|------|--------|
| 5.1–5.2 | Exact rational extrapolation weights | `ExtrapolationWeights.weights` + `exact_rational` | AV3, AV4 (sum = 1 ± 1e-12) | [C][T] |
| 5.15 | Extrapolate every time sample | `runPipeline` extrapolates history before rainflow | StressHistory.ExtrapolationIsAppliedBeforeRainflow | [C][T] |
| 5.19 | C1 = FAT^m1 · NC | `SNCurve::c1()` | SNCurve tests | [C][T] |
| 5.20 | Knee stress ΔσD, N(ΔσD)=Nknee | `SNCurve::kneeStressMpa()` | AV7 | [C][T] |
| 5.21 | C2 = ΔσD^m2 · Nknee | `SNCurve::c2()` | SNCurve tests | [C][T] |
| 5.22 | Cut-off ΔσL, N(ΔσL)=Ncut | `SNCurve::cutOffStressMpa()` | AV8 | [C][T] |
| 5.23–5.24 | CA plateau below fatigue limit | `SNCurve::evaluate` (CA branch) | ConstantAmplitudePlateau test | [C][T] |
| 5.25 | VA primary above knee, secondary below | `SNCurve::evaluate` (VA branch) | BranchesAreSelectedConsistently | [C][T] |
| 5.26 | Miner D = Σ n_i / N_i | `MinerDamageCalculator::compute` | OneBinIdentity, CriticalAtUnity | [C][T] |
| 5.27 | Thickness correction identity t=tref | `ThicknessCorrection` | Thickness.IdentityAtReferenceThickness | [C][T] |

## Chapter 6 — Research Methodology and Experimental Design

| Item | Requirement | Implementation | Test | Status |
|------|-------------|----------------|------|--------|
| Reference-distance interval | Nominal / lower / upper per distance | `DistanceInterval`, `RobustnessOptions` | Robustness.RejectsInvalidIntervals | [C][T] |
| Corner evaluations | Linear extrapolation interval bounds | `RobustnessStudy::run` corners | Robustness unit tests | [C][T] |
| Sampling of reference-distance space | Configurable samples per axis | `RobustnessOptions.samples_per_axis` | Robustness unit tests | [C][T] |
| Twelve-run FEA matrix | Mesh × weld × method × distance | Refined Gmsh/CalculiX workflow and `MeshStudyData` / `MeshLevel` | Two refined geometry variants assessed; complete matrix not run | [C][P] |
| GCI where applicable | Monotonic + 3-level check | `GCIAnalysis.available`, monotonic detection | Mesh study unit tests | [C][T] |
| Non-monotonic detection | Report actual response | `MeshStudyResult.monotonic` / `nonMonotonic` | Mesh study unit tests | [C][T] |

## Chapter 7 — Software Requirements and System Architecture

| FR | Requirement | Implementation | Test | Status |
|----|-------------|----------------|------|--------|
| FR1 | Windows desktop GUI | `hsa-uq-desktop` (Qt 6 Widgets) | — | [C] |
| FR2 | CLI | `hsa-uq-cli` (`run`, `validate`, `verify`, `info`) | — | [C] |
| FR3 | JSON/CSV import + validation | `configuration_json.cpp`, `csv_io.cpp` | Configuration/Infrastructure tests | [C][T] |
| FR4 | HTML dashboard + report | `ReportGenerator::generate` | — | [C] |
| FR5 | Deterministic audit | `AuditLogger::deterministicRecord` | Serialization/audit tests | [C][T] |
| FR6 | Volatile audit | `AuditLogger::volatileRecord` | Serialization/audit tests | [C][T] |
| FR7 | SHA-256 checksums | `sha256.cpp` | Infrastructure tests | [C][T] |
| FR8 | CMake build | `CMakeLists.txt`, presets | Build succeeds | [C] |
| FR9 | Git + CI | `.git`, `.github/workflows/` (pending) | — | [C][P] |

## Chapter 8 — C++20 Implementation Design

| Item | Requirement | Implementation | Test | Status |
|------|-------------|----------------|------|--------|
| Result<T,Error> | C++20-compatible error model | `Result<T, Error>` | — | [C] |
| Error taxonomy | Schema/Config/Input/Numerical/Internal | `ErrorCode` enum | Error-handling tests | [C][T] |
| No Qt in domain | Domain layer Qt-free | `hsa_core` has no Qt link | — | [C] |
| Const correctness / RAII / smart pointers | Code quality | Throughout `src/` | — | [C] |
| Strongly typed enums | `FatigueConvention`, `RainflowConvention`, `DataOrigin` | Headers | Parse/validation tests | [C][T] |

## Chapter 9 — Verification and Validation Protocol

| AV | Requirement | Implementation | Test | Status |
|----|-------------|----------------|------|--------|
| AV1 | Linear field exact | `LinearExtrapolation` | AV1 (passed) | [C][T] |
| AV2 | Quadratic field exact | `QuadraticExtrapolation` | AV2 (passed) | [C][T] |
| AV3 | Linear weights sum = 1 ± 1e-12 | `ExtrapolationWeights::sum` | AV3 (passed) | [C][T] |
| AV4 | Quadratic weights sum = 1 ± 1e-12 | `ExtrapolationWeights::sum` | AV4 (passed) | [C][T] |
| AV5 | Rainflow Appendix A example | `RainflowCounter::countReversals` | AV5 (passed) | [C][T] |
| AV6 | N(FAT) = 2×10^6 | `SNCurve::evaluate` | AV6 (passed) | [C][T] |
| AV7 | S-N continuity at knee | `SNCurve::kneeStressMpa` | AV7 (passed) | [C][T] |
| AV8 | S-N cut-off behaviour | `SNCurve::cutOffStressMpa` | AV8 (passed) | [C][T] |
| AV9 | One-bin Miner D = n/N | `MinerDamageCalculator` | AV9 (passed) | [C][T] |
| AV10 | Thickness identity at t=tref | `ThicknessCorrection` | AV10 (passed) | [C][T] |

## Chapter 10 — Evaluation Plan and Results Status

| Item | Requirement | Implementation | Status |
|------|-------------|----------------|--------|
| Mesh convergence | Coarse/medium/refined h ≈ 2/1/0.5 mm | `MeshLevel.characteristic_size_mm`; two refined weld variants executed | The two geometry variants are not a mesh-convergence sequence; full study [P] |
| Twelve-run matrix | Run 1–12 per §9 table | Gmsh/CalculiX workflow and `MeshStudyData` levels | Two refined variants completed through `AssessmentService`; full matrix [P] |
| GCI | Only if assumptions satisfied | `GCIAnalysis.available` gated on monotonicity | [C][T] |
| Independent comparison | py_fatigue | Rainflow comparison in `scripts/python/pyfatigue_compare.py` | Executed; four-point methods were not equivalent |
| Reproducibility package | Hashes + audit + versions | SHA-256 + deterministic/volatile audit | [C][T] |

## Chapter 11 — Project Management, Risks and Reproducibility

| Item | Requirement | Implementation | Status |
|------|-------------|----------------|--------|
| Determinism | Stable serialization, ordered output | `nlohmann::ordered_json`, audit | [C][T] |
| Reproducibility checklist | Appendix C | SHA-256 dataset + config checksums | [C][T] |
| Limitations documented | No fabricated results | `docs/KNOWN_LIMITATIONS.md` | [C] |

## Appendices

| Appendix | Requirement | Implementation | Test | Status |
|----------|-------------|----------------|------|--------|
| Appendix A | Worked rainflow example | `RainflowCounter` reproduces it | AV5 (passed) | [C][T] |
| Appendix B | Analytical extrapolation checks | Linear/quadratic field reproduction | AV1, AV2 (passed) | [C][T] |
| Appendix C | Reproducibility checklist | Audit + hashes + version pinning | — | [C] |

**Summary:** Analytical verifications AV1–AV10 are implemented and passing. Two refined FEA geometry variants were completed through generated CSV assessment, but their proportional load histories are synthetic and they do not complete the twelve-run matrix or establish mesh convergence. The py_fatigue comparison was executed and found its four-point method is not equivalent to the thesis-specific convention. See [`PROJECT_STATUS.md`](../PROJECT_STATUS.md) and [`Known Limitations`](KNOWN_LIMITATIONS.md).
