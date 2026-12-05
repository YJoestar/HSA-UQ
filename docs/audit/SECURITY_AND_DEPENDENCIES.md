# HSA-UQ — Security and Dependency Audit

## Dependencies and licenses

| Dependency | Purpose | Version | License | Runtime bundled? |
|------------|---------|---------|---------|------------------|
| Qt 6 (Widgets, Svg) | Desktop GUI | 6.12.1 | LGPLv3/GPLv3 | Yes (DLLs via windeployqt) |
| nlohmann/json | JSON config | vendored (header-only) | MIT | Yes (vendored header) |
| GoogleTest | Unit tests | 1.18.0 | BSD | Test-only, not bundled |
| CLI11 | CLI parsing | MSYS2 package | BSD | Yes (linked) |
| Plotly.js | Offline HTML reports | vendored | MIT | Yes (vendored in resources/) |
| CalculiX | FEA solver (external) | ccx_i8 via MSYS2 | GPL/LGPL | External, not bundled |
| Gmsh | Meshing (external) | MSYS2 package | GPL | External, not bundled |

No new runtime dependencies were introduced. Qt is deployed dynamically (LGPL compliance). Qt Graphs is NOT used (GPLv3 consequences avoided).

## Input security

- CSV parsing: strict numeric parsing, non-finite rejection, duplicate/monotonic timestamp rejection, column-length validation — no silent row discarding
- JSON config: strict schema validation; rejects missing fields, wrong types, wrong schema versions, user-supplied extrapolation weights (weights computed from method + distances)
- Paths with spaces and Unicode supported
- Missing files, permission failures, read-only directories produce clear errors

## HTML report security

- User-provided project names, dataset labels, and metadata are HTML-escaped via `htmlEscape()` before insertion into report HTML
- No HTML injection vector from assessment metadata
- No external CDN dependencies — Plotly.js vendored locally, reports open offline

## Process execution

- External solver (CalculiX) invoked via safe process-execution API, not shell command strings constructed from user input
- Solver version detection; honest status reporting if solver unavailable

## Audit logging

- Deterministic audit: input hashes (SHA-256), configuration, coefficients, results — no secrets
- Volatile audit: timestamp, hostname, compiler, runtime environment — no credentials
- Logs written under %LOCALAPPDATA%\HSA-UQ\logs (diagnose.ps1)

## Known limitations

- No static-analysis toolchain (clang-tidy/cppcheck) installed on this Windows/MinGW environment; `.clang-tidy` config and compile_commands.json provided for CI
- ASan/UBSan sanitizer runtime libraries not installed; sanitizer builds cannot link (documented in BUG-008)
- `.gitignore` has trailing encoding garbage lines (cosmetic, BUG-007)
