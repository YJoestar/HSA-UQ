# HSA-UQ — Changelog

## [1.0.0] — 2026-12-04

### Added
- C++20 computational engine with layered architecture (domain/application/infrastructure).
- IIW linear and quadratic extrapolation with exact rational weights.
- Documented four-point rainflow counting (thesis Appendix A convention).
- IIW FAT-class S-N curve with CA and VA branches.
- IIW thickness correction.
- Palmgren–Miner damage with per-bin contributions and criticality flag.
- Reference-distance robustness study (nominal, corners, sampling, containment).
- Mesh sensitivity and GCI analysis.
- CLI (`run`, `validate`, `verify`, `info`).
- Qt 6 desktop GUI.
- Offline HTML scientific report with vendored Plotly.js.
- Deterministic + volatile audit logging with SHA-256 checksums.
- GoogleTest verification suite: 52 tests, 12 suites, all passing (AV1–AV10).
- Demonstration synthetic dataset and example configuration.
- Versioned JSON configuration loading and validation.
- Strict CSV import validation.

### Changed
- None (initial release).

### Deprecated
- None.

### Removed
- None.

### Fixed
- None.

### Security
- No credentials or secrets in the repository. Build artifacts excluded via `.gitignore`.
