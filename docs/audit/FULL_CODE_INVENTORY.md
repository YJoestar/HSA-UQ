# HSA-UQ — Full Code Inventory (Phase 1)

## Repository baseline (recorded at start of exhaustive audit)

| Item | Value |
|------|-------|
| Branch | `main` |
| Remote | `origin` → https://github.com/YJoestar/HSA-UQ.git |
| Sync | Up to date with `origin/main` |
| Latest commit | `63af770` feat(fea): add CalculiX finite-element integration |
| Working tree | Clean for tracked files; untracked artifacts exist (see below) |
| Thesis PDF | `TheseHCQ.pdf` + `thesis_text.txt` (extraction) |

## Top-level directory structure

| Path | Type | Purpose |
|------|------|---------|
| `.clang-tidy` | file | Clang-tidy static-analysis configuration |
| `.gitignore` | file | Git ignore rules |
| `Build-And-Run-HSA-UQ.cmd` | file | Windows build-and-run launcher |
| `CMakeLists.txt` | file | Root CMake build configuration |
| `CMakePresets.json` | file | CMake presets (windows-release, windows-debug, core-only) |
| `CHANGELOG.md` | file | Project changelog |
| `LICENSE` | file | Project license |
| `PROJECT_STATUS.md` | file | Project status tracking |
| `README.md` | file | Project README |
| `Run-HSA-UQ.cmd` | file | One-click Windows launcher |
| `TheseHCQ.pdf` | file | Research thesis (primary specification) |
| `thesis_text.txt` | file | Extracted thesis text |
| `thesis_preview.pdf` | file | Thesis preview |
| `.github/` | dir | CI workflows |
| `.venv/` | dir | Python virtual environment |
| `.venv-py311/` | dir | Python 3.11 virtual environment |
| `build/` | dir | CMake build output |
| `CQ/` | dir | Duplicate source tree (untracked, not built) |
| `datasets/` | dir | Test/example stress-history CSV datasets |
| `dist/` | dir | Portable Windows distribution |
| `docs/` | dir | Documentation |
| `examples/` | dir | Example assessment configurations |
| `fea/` | dir | FEA geometry, meshes, CalculiX decks, experiments |
| `include/` | dir | Public C++ headers |
| `release/` | dir | Release artifacts |
| `reports/` | dir | Generated assessment reports |
| `resources/` | dir | Qt resources (icons, Plotly.js, translations, branding) |
| `schemas/` | dir | Versioned JSON input schema |
| `scripts/` | dir | PowerShell and Python helper scripts |
| `src/` | dir | First-party C++ source |
| `tests/` | dir | GoogleTest unit/integration tests |
| `translations/` | dir | Qt translation source files (.ts/.qm) |

## Untracked artifacts (not part of delivered source)

| Path | Notes |
|------|-------|
| `hsa-uq-slim.zip` | Release archive (untracked) |
| `test_run_full.log` | Test execution log (untracked) |
| `plate_fillet_1.0.*` | CalculiX scratch files at root (untracked) |
| `-V.*` | CalculiX scratch files at root (untracked) |
| `build/`, `dist/`, `reports/`, `release/` | Generated outputs (untracked) |
| `CQ/` | Duplicate divergent source tree (untracked) |

## Include directory — public headers

| Header | Layer | Responsibility |
|--------|-------|----------------|
| `include/hsa/` | root package | HSA-UQ namespace root |

## Source directory — first-party implementation

| Path | Layer | Responsibility |
|------|-------|----------------|
| `src/cli/` | CLI | Command-line interface |
| `src/domain/` | Domain | Computational engine (no Qt) |
| `src/application/` | Application | Assessment orchestration |
| `src/infrastructure/` | Infrastructure | I/O, JSON, CSV, SHA-256, audit, FEA execution |
| `src/gui/` | Presentation | Qt 6 Widgets desktop application |
| `src/gui/theme/` | Presentation | Theme system, palettes, component styles |
| `src/reporting/` | Infrastructure | HTML/Plotly.js report generation |

## Tests directory

| Path | Type | Responsibility |
|------|------|----------------|
| `tests/unit/` | GoogleTest | Unit/verification/integration tests |

## Schemas directory

| Path | Type | Responsibility |
|------|------|----------------|
| `schemas/` | JSON schema | Versioned input configuration schema |

## Datasets directory

| Path | Type | Responsibility |
|------|------|----------------|
| `datasets/` | CSV data | Test/example stress-history files |

## Examples directory

| Path | Type | Responsibility |
|------|------|----------------|
| `examples/` | JSON config | Example assessment configurations |

## FEA directory

| Path | Type | Responsibility |
|------|------|----------------|
| `fea/` | FEA | Geometry, meshes, CalculiX decks, twelve-run experiments |

## Scripts directory

| Path | Type | Responsibility |
|------|------|----------------|
| `scripts/` | PowerShell/Python | Build, test, package, diagnostics helpers |

## Resources directory

| Path | Type | Responsibility |
|------|------|----------------|
| `resources/` | Qt resources | Icons, Plotly.js (vendored), translations, branding, demo data |

## Docs directory

| Path | Type | Responsibility |
|------|------|----------------|
| `docs/` | Markdown | Architecture, user guide, developer guide, audit reports |

## Files to inventory next

The following source trees need function-level inventory:
- `include/hsa/` — all headers
- `src/domain/` — all domain implementations
- `src/application/` — all application implementations
- `src/infrastructure/` — all infrastructure implementations
- `src/gui/` — all GUI implementations
- `src/cli/` — CLI implementation
- `tests/unit/` — all test implementations
