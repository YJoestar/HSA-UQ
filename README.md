# HSA-UQ — Hot-Spot Analysis with Uncertainty Quantification

A reproducible C++20 computational framework and Qt 6 desktop application for structural hot-spot stress fatigue assessment of welded plate joints, evaluating numerical and methodological sensitivity, and producing auditable engineering reports.

## Research context

**Research title:** Numerical Sensitivity and Uncertainty Propagation in Finite-Element-Based Hot-Spot Stress Fatigue Assessment of Welded Structures.

**Primary specification:** `thesis_preview.pdf` (the accompanying research thesis).

**Target users:** civil and structural engineers, university professors, and engineering researchers. The application prioritises usability, clarity, scientific credibility and traceability.

## What HSA-UQ does

- **IIW linear extrapolation** — exact rational weights 5/3 and −2/3 at 0.4t and 1.0t (weights sum to 1).
- **IIW quadratic extrapolation** — exact rational weights 63/25, −56/25, 18/25 at 0.4t, 0.9t and 1.4t (weights sum to 1).
- **Stress-history extrapolation** — applied to every time sample before rainflow counting (thesis §5.3).
- **Rainflow cycle counting** — documented four-point procedure (thesis Chapter 5 / Appendix A); full cycle weight 1.0, half-cycle 0.5.
- **IIW FAT-class S-N evaluation** — constant-amplitude (CA) and variable-amplitude (VA) branches, knee stress ΔσD, cut-off stress ΔσL.
- **IIW thickness correction** — σ·(tref/t)^nt, applied only when t > tref; identity at t = tref.
- **Palmgren–Miner cumulative damage** — D = Σ n/N with per-bin contributions and criticality flag (conventional D ≥ 1).
- **Reference-distance robustness study** — nominal, corner and sampled evaluations with containment checks.
- **Mesh sensitivity + GCI** — monotonic detection, refinement ratio, apparent order.
- **Offline HTML scientific report** — Plotly.js vendored locally (no CDN), print-friendly, generated from actual assessment data.
- **Deterministic + volatile audit logging** — SHA-256 input and configuration checksums.
- **Command-line interface** — `run`, `validate`, `verify` (AV1–AV10), `info`.
- **Qt 6 desktop GUI** — overview, import, configuration, run, results, sensitivity, mesh study, benchmark, history, settings/about.

## Scientific scope (in scope)

Welded plate joints; IIW type "a" structural hot spots; IIW linear and quadratic extrapolation; ASTM E1049-style rainflow counting with an explicitly documented convention; IIW hot-spot FAT-class S-N; CA and VA conventions; IIW thickness correction; Palmgren–Miner damage; deterministic parameter sensitivity; reference-distance robustness; finite-element mesh sensitivity experiments; reproducible benchmark execution.

## Explicitly NOT implemented

- General-purpose finite-element solver
- Weld-root fatigue assessment
- Effective notch stress analysis
- Multiaxial critical-plane fatigue
- General-purpose proprietary FEA result import
- Universal structural-code support
- Probabilistic propagation through rainflow
- Experimental fatigue-life validation without actual experimental evidence

## Repository layout

```
HSA-UQ/
  CMakeLists.txt            CMake build (C++20)
  CMakePresets.json         Configure/build presets
  PROJECT_STATUS.md         Feature, build, test and FEA status
  thesis_preview.pdf              Research thesis (source of truth)
  include/hsa/              Public C++ headers (domain layer, no Qt)
  src/                      Domain, application, infrastructure, GUI, CLI, reporting
  tests/unit/               GoogleTest verification suite (52 tests)
  datasets/synthetic/       Demonstration stress history
  examples/demo/            Example assessment configuration
  resources/web/plotly.min.js Vendored offline Plotly.js
  resources/icons/hsa-uq.svg Application icon
  schemas/                  Versioned JSON input schema
  docs/                     Architecture, decisions, traceability, limitations, guides
  scripts/windows/          PowerShell build, test, package, bootstrap
  .github/workflows/        CI (Windows compile + core tests)
```

## Prerequisites

- CMake 3.21+
- C++20 compiler (g++ 16.2 tested)
- Qt 6 (Widgets, Svg) — matched to the compiler toolchain
- GoogleTest (for tests)
- CLI11, nlohmann/json (headers)

The MSYS2 ucrt64 toolchain provides all of these.

## Build

```powershell
# Configure (Release)
cmake --preset windows-release

# Build core + CLI + tests
cmake --build build/Release --config Release

# Build Qt desktop GUI
cmake --build build/Release --config Release --target hsa-uq-desktop

# Run the full verification suite
ctest --test-dir build/Release --output-on-failure
```

Or build each CMake build directory separately:

```powershell
cmake -S . -B build/core -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build/core
```

## Run

### CLI

```powershell
.\build\core\bin\hsa-uq-cli.exe info
.\build\core\bin\hsa-uq-cli.exe verify
.\build\core\bin\hsa-uq-cli.exe validate examples/demo/assessment.json
.\build\core\bin\hsa-uq-cli.exe run examples/demo/assessment.json --out reports/demo
```

### Desktop GUI

```powershell
.\build\gui\bin\hsa-uq-desktop.exe
```

## Tests

52 tests across 12 suites, all passing:

```powershell
cd build\test\bin
.\hsa-uq-tests.exe
# or via CTest
ctest --test-dir build\test --output-on-failure
```

## Report generation

Run an assessment with `--out` to produce a standalone offline HTML report, results JSON, configuration JSON, deterministic audit and volatile audit. The HTML report opens without an internet connection (Plotly.js is vendored locally) and includes print-friendly styling for browser PDF export.

## Documentation

| Document | Location |
|----------|----------|
| Project status | PROJECT_STATUS.md |
| Architecture | docs/ARCHITECTURE.md |
| Decisions & assumptions | docs/DECISIONS.md |
| Thesis traceability | docs/THESIS_TRACEABILITY.md |
| Known limitations | docs/KNOWN_LIMITATIONS.md |
| Validation report | docs/VALIDATION_REPORT.md |
| Mathematical model | docs/MATHEMATICAL_MODEL.md |
| Research references | docs/RESEARCH_REFERENCES.md |
| Reproducibility | docs/REPRODUCIBILITY.md |
| Developer guide | docs/DEVELOPER_GUIDE.md |
| User guide | docs/USER_GUIDE.md |
| Codebase audit | docs/engineering/CODEBASE_AUDIT.md |
| Performance baseline/results | docs/engineering/PERFORMANCE_BASELINE.md, docs/engineering/PERFORMANCE_RESULTS.md |
| Cleanup ledger | docs/engineering/CLEANUP_LEDGER.md |
| Final engineering audit | docs/engineering/FINAL_AUDIT.md |

## CI

GitHub Actions workflows (`.github/workflows/`) build on Windows, run the core unit tests, and check formatting/static analysis.

## Windows deployment

`scripts/windows/` contains `bootstrap.ps1`, `build.ps1`, `test.ps1` and `package.ps1` for reproducible release packaging.

## License

See `LICENSE`.

## Citation

If you use HSA-UQ in research, cite the accompanying thesis `thesis_preview.pdf` and note the schema version (`1.0`) and the documented rainflow convention.
