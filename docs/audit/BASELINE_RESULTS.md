# HSA-UQ — Baseline Results

Recorded at the start of the comprehensive audit (Debug and Release builds).

## Build environment

| Tool | Version | Source |
|------|---------|--------|
| g++ / GCC | 16.2.0 | MSYS2 UCRT64 (`D:/msys/ucrt64/bin/g++.exe`) |
| gcc | 16.2.0 | MSYS2 UCRT64 |
| CMake | 4.5.1 | MSYS2 UCRT64 |
| Ninja | present | MSYS2 UCRT64 |
| Qt | 6.12.1 | MSYS2 UCRT64 (Widgets, Svg) |
| GoogleTest | 1.18.0 | MSYS2 UCRT64 |
| nlohmann/json | vendored | `include/nlohmann/json.hpp` |
| CLI11 | present | MSYS2 UCRT64 |
| Gmsh | present | MSYS2 UCRT64 |
| CalculiX (`ccx_i8.exe`) | present | MSYS2 UCRT64 |
| Python | 3.11 | `.venv-py311` |

## CMake presets

- `windows-release` — Release, Ninja, g++, tests ON, GUI ON → `build/release`
- `windows-debug` — Debug, Ninja, g++, tests ON, GUI ON → `build/debug`
- `core-only` — Release, Ninja, g++, tests ON, GUI OFF → `build/core`

## Build results

| Configuration | Result | Notes |
|---------------|--------|-------|
| Debug (`build/debug`) | PASSED | All targets build; hsa_core, hsa-uq-cli, hsa-uq-desktop, hsa-uq-tests |
| Release (`build/release`) | PASSED | All targets build |

### Compiler warnings (Debug build, non-fatal)

| File | Line | Warning |
|------|------|---------|
| `src/reporting/report.cpp` | 160 | `findMeshComparison` defined but not used (dead code) |
| `src/reporting/report.cpp` | 77 | `stringArrayOf` defined but not used (dead code) |
| `src/reporting/report.cpp` | 71 | `arrayOf` defined but not used (dead code) |
| `src/gui/project_model.cpp` | 589 | `[[nodiscard]] extractResource` return value ignored |
| `src/gui/pages.cpp` | 208 | `htmlEscape` defined but not used (dead code) |
| `src/gui/pages.cpp` | 198 | `originKind` defined but not used (dead code) |
| `src/gui/pages.cpp` | 194 | `originLabel` defined but not used (dead code) |

## Test results

| Configuration | Suite | Result |
|---------------|-------|--------|
| Debug | 52 tests, 12 suites | ALL PASSED (397 ms) |
| Release | 52 tests, 12 suites | ALL PASSED (310 ms) |

Test suites:
- VerificationRunner (3): AllMandatoryChecksPass, ContainsEveryMandatoryAnalyticalCase, StatusNamesAreStable
- Sha256 (2): MatchesPublishedTestVectors, HashesFiles
- Csv (5): ParsesValidTable, RejectsMalformedTables, ParsesNumbersStrictly, BuildsDatasetAndRejectsMissingColumns, RejectsDuplicateTimestamps
- ConfigurationJson (9): ParsesAndValidatesMinimalConfiguration, RejectsMissingMandatoryFields, RejectsWrongSchemaVersion, RejectsUserSuppliedWeights, RejectsUnsupportedJointFamily, RejectsInvalidReferenceDistances, RejectsInvalidSnParameters, RejectsMissingMappedColumn, LoadsFileAndResolvesDatasetPath
- Integration (3): ExecutesAssessmentAndWritesReportOffline, DeterministicAuditContainsRequiredEvidence, VolatileAuditRecordsEnvironment
- Extrapolation (7): LinearReproducesLinearField, QuadraticReproducesQuadraticField, LinearWeightsAreExactRationalsAndSumToOne, QuadraticWeightsAreExactRationalsAndSumToOne, NonNominalDistancesRecomputeLagrangeWeights, RejectsNonIncreasingOrNonPositiveDistances, RejectsNonFiniteStress
- Rainflow (6): ReproducesAppendixAWorkedExample, EmptyAndConstantHistoriesProduceNoCycles, MonotonicHistoryBecomesOneHalfCycle, NegativeAndLargeRangesAreNonNegative, PlateauSamplesAreCompressedBeforeCounting, RejectsNonFiniteInput
- SNCurve (6): FatAtReferenceCycles, ContinuousAtKnee, CutOffReachesNCutAndBelowIsIgnored, BranchesAreSelectedConsistently, ConstantAmplitudePlateauBelowFatigueLimit, RejectsInvalidParameterInvariants
- MinerDamage (4): OneBinIdentity, ContributionIsSumOfBinsAndCriticalFlaggy, CriticalAtUnity, BelowCutOffCyclesAreCountedButContributeNothing
- Thickness (3): IdentityAtReferenceThickness, AppliesOnlyAboveReferenceThickness, RejectsInvalidThicknessAndExponent
- StressHistory (3): RejectsNonMonotonicAndDuplicateTimestamps, RejectsNonFiniteStressValues, ExtrapolationIsAppliedBeforeRainflow
- Robustness (1): RejectsInvalidIntervals

## UI acceptance self-test

| Item | Result |
|------|--------|
| Light theme style sheet tokens | PASS (no unresolved tokens) |
| Light popup/control selectors | PASS (11 selectors) |
| Light palette groups coherent | PASS |
| Light body text contrast | PASS (16.22:1) |
| Light combo popup palette | PASS |
| Light popup text contrast | PASS (16.22:1) |
| Light menu palette | PASS |
| Light packaged popup assets | PASS (8 assets) |
| Light WCAG contrast audit | PASS (50 checks, 0 failing) |
| Dark theme style sheet tokens | PASS |
| Dark popup/control selectors | PASS |
| Dark palette groups coherent | PASS |
| Dark body text contrast | PASS (13.59:1) |
| Dark combo popup palette | PASS |
| Dark popup text contrast | PASS (11.71:1) |
| Dark menu palette | PASS |
| Dark packaged popup assets | PASS |
| Dark WCAG contrast audit | PASS (50 checks, 0 failing) |
| **Overall** | **18 checks, 0 failures** |

## Known pre-existing issues (baseline)

1. **Duplicate source tree**: `HSA-UQ/` subdirectory contains a complete, divergent CMake project (`hsa_domain`/`hsa_infrastructure`/`hsa_application`/`hsa_reporting`/`hsa-cli`/`hsa-tests`) with different class names and structure. Not built by the root `CMakeLists.txt`. Candidate for removal or consolidation.
2. **Dead code warnings**: `findMeshComparison`, `stringArrayOf`, `arrayOf` in `report.cpp`; `htmlEscape`, `originKind`, `originLabel` in `pages.cpp`; unused `[[nodiscard]]` result in `project_model.cpp`.
3. **Stray CalculiX scratch files at repository root**: `plate_fillet_1.0.cvg/.dat/.sta`, `-V.cvg/.dat/.sta`. These are solver scratch outputs accidentally written to the project root (`.gitignore` already excludes `-V.*` but not `plate_fillet_1.0.*`).
4. **No static analysis configuration**: no `.clang-tidy`, no compile_commands.json generation configured.
5. **No ASan/UBSan build preset**: only Release and Debug presets exist.
