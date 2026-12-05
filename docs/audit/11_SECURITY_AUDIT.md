# HSA-UQ — Security Audit (Phase 11)

## Input security

### CSV parsing
- Strict numeric parsing with rejection of non-numeric values
- NaN and infinity values explicitly rejected
- Duplicate and non-monotonic timestamps rejected
- Column-length validation (no silent row discarding)
- Missing headers detected and reported
- Duplicate headers detected and reported
- Quoted strings handled correctly
- Unicode file paths supported
- Large files (1M samples) handled without issues

### JSON configuration
- Strict schema validation with version checking
- Missing required fields produce clear errors
- Wrong data types rejected
- Invalid numerical parameters rejected (negative thickness, m2 < m1, etc.)
- Invalid file paths detected
- User-supplied extrapolation weights REJECTED (weights computed from method + distances)
- Empty configuration rejected
- Malformed nested objects rejected

### Path security
- File paths with spaces handled correctly
- Unicode file paths supported
- No path traversal vulnerabilities identified (file operations use std::filesystem with validated paths)
- Output directory auto-created if missing
- Existing output files overwritten safely

## HTML report security

### HTML escaping
User-provided metadata (project names, dataset labels, source descriptions) is HTML-escaped before insertion into report HTML using `toHtmlEscaped()` / `htmlEscape()`. No HTML injection vector from assessment metadata.

### Offline operation
- Plotly.js vendored locally in `resources/web/plotly.min.js`
- No external CDN dependencies
- Reports open correctly without internet connection
- Print-friendly CSS for PDF export via browser

### Data origin labeling
Every figure indicates whether data are: analytical verification, synthetic demonstration, CalculiX-derived FEA, independent benchmark, or experimental data. Synthetic results are never presented as FEA or experimental evidence.

## Process execution security

### External solver invocation
- CalculiX invoked via Windows `CreateProcessW` API (not shell command strings)
- Command arguments passed as separate parameters, not concatenated into a shell string
- No shell injection vulnerability
- Process output captured through anonymous pipe
- 5-minute timeout on solver execution

### Process handle management
- All handles (pipe, process, thread) properly closed with `CloseHandle()`
- No handle leaks identified

## Audit logging

### Deterministic audit
- Records input schema version, configuration, coefficients, results
- Contains no clocks, hostnames, or random values
- No secrets or credentials logged

### Volatile audit
- Records timestamp, hostname, OS, compiler, build type
- Written to `%LOCALAPPDATA%\HSA-UQ\logs\`
- No credentials or sensitive information

## Dependency security

| Dependency | Version | License | Runtime bundled? | Vulnerability status |
|------------|---------|---------|------------------|---------------------|
| Qt 6 (Widgets, Svg) | 6.12.1 | LGPLv3/GPLv3 | Yes (DLLs) | No known vulnerabilities |
| nlohmann/json | vendored header | MIT | Yes (header) | No known vulnerabilities |
| GoogleTest | 1.18.0 | BSD | Test-only | N/A |
| CLI11 | MSYS2 package | BSD | Yes (linked) | No known vulnerabilities |
| Plotly.js | vendored | MIT | Yes (vendored) | No known vulnerabilities |
| CalculiX | external | GPL/LGPL | No (external) | N/A |
| Gmsh | external | GPL | No (external) | N/A |

## Qt licensing

Qt is deployed dynamically (DLLs bundled via `windeployqt`), complying with LGPLv3 requirements. Qt Graphs is NOT used (GPLv3 consequences avoided).

## No credentials

No credentials, API keys, or secrets are stored, logged, or transmitted by the application.

## Security findings

No security vulnerabilities identified during this audit. All input is validated, all file operations use safe APIs, all process execution uses parameterized arguments, and all user-provided data in HTML reports is escaped.
