# HSA-UQ — OOP Architecture Audit (Phase 08)

## Architecture overview

HSA-UQ implements a layered architecture with inward dependency direction:

```
Presentation (GUI, CLI)
    ↓ depends on
Application (assessment service, repositories)
    ↓ depends on
Domain (extrapolation, rainflow, S-N, damage, thickness, pipeline, robustness, mesh study)
    ↓ depends on
Infrastructure (JSON, CSV, SHA-256, audit, FEA execution, reporting)
```

## Dependency direction verification

| Layer | Depends on | Verified |
|-------|-----------|----------|
| Presentation | Application, Infrastructure, Domain (indirectly) | YES |
| Application | Domain, Infrastructure | YES |
| Domain | Infrastructure (SHA-256, CSV), Standard Library only | YES (NO Qt dependency) |
| Infrastructure | Standard Library, Qt (reporting only), nlohmann/json | YES |

## Domain layer independence

The domain layer (`src/domain/`, `include/hsa/` domain headers) has ZERO dependency on Qt. All domain types use only the C++ standard library. This was verified by inspecting all domain header and source files — none include any Qt headers.

## GUI independence from calculations

GUI classes (`src/gui/`) do not perform engineering calculations. They delegate all computational work to domain layer types through the application layer (`AssessmentService`). GUI widgets are purely presentational.

## Class inventory and responsibilities

### Domain classes

| Class | Responsibility | Dependencies |
|-------|---------------|--------------|
| ReferencePoint | Reference distance location | None |
| StressHistory / StressDataset | Time history with column mapping | Infrastructure (CSV) |
| StressSample | Individual stress sample | None |
| ExtrapolationResult | Extrapolated stress result | Domain |
| ExtrapolationStrategy (interface) | Extrapolation algorithm interface | Domain |
| LinearExtrapolation | IIW linear extrapolation (5/3, −2/3) | Domain |
| QuadraticExtrapolation | IIW quadratic extrapolation (63/25, −56/25, 18/25) | Domain |
| RainflowCounter | Thesis four-point rainflow counting | Domain |
| CycleCount / CycleHistogram | Rainflow cycle binning | Domain |
| SNParameters | S-N curve parameters | Domain |
| SNCurve | FAT-class S-N evaluation (CA/VA) | Domain |
| ThicknessCorrection | IIW thickness correction | Domain |
| DamageContribution | Individual Miner damage contribution | Domain |
| DamageResult | Palmgren-Miner damage result | Domain |
| RobustnessStudy | Reference-distance sensitivity study | Domain |
| RobustnessResult | Robustness study results | Domain |
| AssessmentConfiguration | Complete assessment configuration | Domain |
| AssessmentResult | Complete assessment result | Domain |
| AssessmentService | Assessment orchestration | Domain, Infrastructure |
| PipelineResult | Pipeline execution result | Domain |
| Pipeline | Full assessment pipeline (extrapolation → thickness → rainflow → damage) | Domain |
| MeshStudy | Mesh convergence analysis | Domain |
| Verification | Analytical verification (AV1-AV10) | Domain |
| Error / ErrorCode | Error taxonomy | None |
| Result<T, Error> | C++20-compatible result type | None |
| Version | Application version | None |

### Infrastructure classes

| Class | Responsibility | Dependencies |
|-------|---------------|--------------|
| CsvParser | CSV parsing | Standard Library |
| ConfigurationJson | JSON schema validation | nlohmann/json |
| Serialization | JSON serialization | nlohmann/json |
| Sha256 | SHA-256 hashing | Standard Library |
| AuditLogger | Deterministic + volatile audit | Infrastructure |
| ReportGenerator | HTML report generation | Qt (reporting only) |
| FEAExecutionService | CalculiX execution and FRD parsing | Windows API, Standard Library |

### GUI classes

| Class | Responsibility | Dependencies |
|-------|---------------|--------------|
| MainWindow | Application shell, navigation, menus | Qt 6 Widgets |
| PageWidget (base) | Base page class | Qt 6 Widgets |
| OverviewPage | Overview screen | Qt 6 Widgets |
| NewAssessmentPage | New assessment wizard | Qt 6 Widgets |
| ImportDatasetPage | Dataset import | Qt 6 Widgets |
| ConfigurationPage | Assessment configuration | Qt 6 Widgets |
| RunAssessmentPage | Run assessment | Qt 6 Widgets |
| ResultsPage | Results display | Qt 6 Widgets |
| SensitivityPage | Sensitivity analysis | Qt 6 Widgets |
| MeshStudyPage | Mesh study | Qt 6 Widgets |
| BenchmarkPage | Benchmark centre | Qt 6 Widgets |
| HistoryPage | Project history | Qt 6 Widgets |
| SettingsPage | Settings / About | Qt 6 Widgets |
| FEAPage | FEA integration | Qt 6 Widgets, Domain |
| ThemeManager | Theme system singleton | Qt 6 Widgets |
| ThemeTokens | Color/typography tokens | None |
| ComponentStyles | QSS generation | None |
| ContrastValidator | WCAG contrast checking | None |
| UiAcceptance | UI acceptance self-test | None |

## SOLID principles assessment

| Principle | Assessment |
|-----------|------------|
| Single Responsibility | Each class has one clear responsibility. No god objects identified. |
| Open/Closed | Extrapolation strategies use interface pattern; new methods can be added without modifying existing code. |
| Liskov Substitution | No deep inheritance hierarchies; composition preferred over inheritance. |
| Interface Segregation | Interfaces are focused (ExtrapolationStrategy has one method). |
| Dependency Inversion | Domain layer does not depend on GUI or infrastructure specifics. |

## No unnecessary inheritance

Inheritance is used only where it provides clear benefit:
- `ExtrapolationStrategy` interface with `LinearExtrapolation` and `QuadraticExtrapolation` implementations
- `PageWidget` base class for all GUI pages (shared model reference and refresh interface)

No inheritance hierarchies created merely to appear object-oriented.

## Code quality

| Metric | Status |
|--------|--------|
| Const correctness | Used throughout |
| RAII | Used for resource management |
| Smart pointers | Used where ownership requires |
| Strongly typed enums | Used for ThemeMode, FEAStatus, FEMeshDensity, etc. |
| Value semantics | Appropriate for small data types |
| No global mutable state | None identified |
| No unnecessary comments | Code is self-explanatory; complex decisions documented in Markdown |
