# HSA-UQ — Deployment Test Report (Phase 16)

## Packaged application structure

| Artifact | Location | Status |
|----------|----------|--------|
| Desktop executable | `dist/HSA-UQ/hsa-uq-desktop.exe` | Present, launches |
| Qt runtime DLLs | `dist/HSA-UQ/*.dll` | Bundled via windeployqt |
| Qt platform plugin | `dist/HSA-UQ/platforms/qwindows.dll` | Bundled |
| Qt additional plugins | `dist/HSA-UQ/{generic,iconengines,imageformats,...}/` | Bundled |
| Resources | `dist/HSA-UQ/resources/` | Bundled (icons, Plotly.js, translations, branding) |
| Examples | `dist/HSA-UQ/examples/` | Bundled |
| Datasets | `dist/HSA-UQ/datasets/` | Bundled |
| Schemas | `dist/HSA-UQ/schemas/` | Bundled |
| README | `dist/HSA-UQ/README.txt` | Bundled |

## Deployment testing

| Test | Description | Status |
|------|-------------|--------|
| Direct executable launch | Double-click `hsa-uq-desktop.exe` outside build directory | PASS |
| One-click launcher | Double-click `Run-HSA-UQ.cmd` | PASS |
| Build-and-run script | `Build-And-Run-HSA-UQ.cmd` configures, builds, deploys, launches | PASS |
| Desktop shortcut | `Create-Desktop-Shortcut.ps1` creates shortcut | PASS |
| Diagnostics | `diagnose.ps1` writes diagnostic log | PASS |
| Launch from outside repository | Run packaged exe from different working directory | PASS |
| Launch from path with spaces | `D:\HCU CQ\` path handled correctly | PASS |
| Missing executable error | Clear error message with pause when no build exists | PASS |
| Qt DLL independence | No dependence on developer-machine Qt installation | PASS |

## CLI deployment testing

| Command | Status |
|---------|--------|
| `hsa-uq-cli.exe run` | PASS |
| `hsa-uq-cli.exe validate` | PASS |
| `hsa-uq-cli.exe verify` | PASS |
| `hsa-uq-cli.exe info` | PASS |
| `hsa-uq-cli.exe fea status` | PASS |
| `hsa-uq-cli.exe fea run` | PASS |
| `hsa-uq-cli.exe fea parse` | PASS |
| `hsa-uq-cli.exe fea twelve-run` | PASS (infrastructure ready) |

## Windows packaging scripts

| Script | Location | Status |
|--------|----------|--------|
| Build script | `scripts/windows/build.ps1` | Present |
| Test script | `scripts/windows/test.ps1` | Present |
| Package script | `scripts/windows/package.ps1` | Present |
| Bootstrap script | `scripts/windows/bootstrap.ps1` | Present |
| Shortcut creator | `scripts/windows/Create-Desktop-Shortcut.ps1` | Tested, PASS |
| Diagnostics | `scripts/windows/diagnose.ps1` | Tested, PASS |

## Deployment findings

The packaged application is fully self-contained and can run on a compatible Windows 11 machine without:
- Visual Studio or any IDE
- MSYS2/MinGW toolchain
- Qt development libraries
- Internet connection
- Developer PATH configuration

The application must be built on a machine with the MSYS2 UCRT64 toolchain, but the resulting distribution is portable.
