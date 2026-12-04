# HSA-UQ — Reproducibility

How to reproduce builds, tests, assessments and reports from source.

## Pinned dependency versions

| Component | Version | Source |
|-----------|---------|--------|
| C++ standard | C++20 | g++ 16.2.0 |
| CMake | 4.5.1 | MSYS2 ucrt64 |
| Compiler | GCC/g++ 16.2.0 | MSYS2 ucrt64 |
| Qt | 6.12.1 (Widgets, Svg) | MSYS2 ucrt64 |
| GoogleTest | bundled with MSYS2 | MSYS2 ucrt64 |
| CLI11 | bundled with MSYS2 | MSYS2 ucrt64 |
| nlohmann/json | 3.11.x (vendored header) | `include/hsa/infrastructure/json.hpp` |
| Plotly.js | 2.35.2 (vendored) | `resources/web/plotly.min.js` |

## Build reproducibility

```powershell
# 1. Configure (Release)
cmake -S . -B build/Release -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release

# 2. Build everything
cmake --build build/Release --config Release --parallel

# 3. Run tests
ctest --test-dir build/Release --output-on-failure

# 4. Run the desktop GUI
.\build\Release\bin\hsa-uq-desktop.exe
```

## Assessment reproducibility

Run an assessment and capture deterministic + volatile audits:

```powershell
.\build\Release\bin\hsa-uq-cli.exe run examples/demo/assessment.json --out reports/demo-001
```

Outputs:
- `reports/demo-001/report.html` — standalone offline HTML report
- `reports/demo-001/results.json` — results
- `reports/demo-001/configuration.json` — configuration
- `reports/demo-001/audit_deterministic.json` — deterministic audit
- `reports/demo-001/audit_volatile.json` — volatile audit

The deterministic audit is byte-identical across runs on the same toolchain for identical inputs (SHA-256 of dataset and configuration recorded). Cross-platform byte-identical determinism is not guaranteed (floating-point).

## Determinism caveat

Same inputs + same toolchain → bit-identical output. Across different compilers/platforms, results agree within a verified numerical tolerance; exact cross-platform determinism is not claimed (see `docs/KNOWN_LIMITATIONS.md`).

## Verification reproducibility

```powershell
.\build\Release\bin\hsa-uq-cli.exe verify
```
Runs AV1–AV10 analytical verification.

## Report reproducibility

Reports are generated from actual assessment data, not hardcoded examples. Plotly.js is vendored locally so the HTML report opens offline. Print-friendly CSS enables browser print-to-PDF.

## Data provenance

Every dataset and mesh level carries a `DataOrigin` (Analytical / Synthetic / CalculixFea / IndependentBenchmark / Experimental). Synthetic demonstration data are labelled and never presented as FEA or experimental evidence. No solver results are fabricated.
