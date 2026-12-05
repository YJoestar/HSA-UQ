# HSA-UQ — Deployment Audit

## Windows packaging (already delivered)

| Artifact | Location | Status |
|----------|----------|--------|
| Desktop executable | `build/release/bin/hsa-uq-desktop.exe` | Built, launches |
| CLI executable | `build/release/bin/hsa-uq-cli.exe` | Built, `run`/`validate`/`verify`/`info` subcommands |
| Qt runtime DLLs | Deployed via windeployqt | Bundled next to exe |
| Qt plugins (platforms, styles, etc.) | Deployed via windeployqt | Bundled |
| Portable distribution | `dist/HSA-UQ/` | Self-contained, gitignored |
| One-click launcher | `Run-HSA-UQ.cmd` | Tested: launches, missing-exe error |
| Build-and-run script | `Build-And-Run-HSA-UQ.cmd` | Tested: configures, builds, deploys, launches |
| Desktop shortcut creator | `scripts/windows/Create-Desktop-Shortcut.ps1` | Tested |
| Diagnostics logger | `scripts/windows/diagnose.ps1` | Tested |
| PowerShell scripts | `scripts/windows/{build,test,package,bootstrap}.ps1` | Existing |

## Deployment verification

- Packaged executable launches outside build directory (tested from `C:\Users\hedib\Desktop`)
- One-click launcher works from File Explorer double-click
- Launcher shows readable error (with pause) when no executable exists
- Launcher works from paths containing spaces (`D:\HCU CQ`)
- Launcher works from CWD outside repository
- windeployqt bundles Qt DLLs + `qwindows.dll` platform plugin
- No dependence on developer-machine Qt installation

## CLI verification

- `hsa-uq-cli.exe run <config> --out <dir>` — executes assessment, writes offline HTML report
- `hsa-uq-cli.exe verify` — runs all 12 analytical verification checks
- `hsa-uq-cli.exe info` — version/compiler/build info
- `hsa-uq-cli.exe --help` — usage

## Offline HTML report

- Generated from actual assessment data (not hardcoded)
- Plotly.js vendored locally (no CDN), opens offline
- Print-friendly CSS for PDF export via browser
- All figures indicate data origin (analytical/synthetic/FEA/benchmark/experimental)

## Known deployment limitations

- Sanitizer builds (ASan/UBSan) cannot link: `-lasan`/`-lubsan` not installed on MinGW toolchain
- CalculiX/Gmsh external solvers present (`ccx_i8.exe`, `gmsh.exe`) but twelve-run FEA experiment not fully executed in this audit cycle
