# HSA-UQ — Deployment Verification

## Packaged Application Structure

| Artifact | Location | Status |
|----------|----------|--------|
| Desktop executable | build/release/bin/hsa-uq-desktop.exe | Present, launches |
| CLI executable | build/release/bin/hsa-uq-cli.exe | Present, launches |
| Qt runtime DLLs | build/release/bin/*.dll | Bundled via windeployqt |
| Qt platform plugin | build/release/bin/platforms/qwindows.dll | Bundled |
| Qt additional plugins | build/release/bin/{platforms,styles,...} | Bundled |
| Portable distribution | dist/HSA-UQ/ | Self-contained |
| One-click launcher | Run-HSA-UQ.cmd | Tested |
| Build-and-run script | Build-And-Run-HSA-UQ.cmd | Tested |
| Desktop shortcut creator | scripts/windows/Create-Desktop-Shortcut.ps1 | Tested |
| Diagnostics logger | scripts/windows/diagnose.ps1 | Tested |

## Deployment Testing Results

| Test | Result | Details |
|------|--------|---------|
| Direct executable launch | PASS | Launches outside build directory |
| One-click launcher | PASS | Double-click Run-HSA-UQ.cmd |
| Build-and-run script | PASS | Configures, builds, deploys, launches |
| Desktop shortcut creator | PASS | Creates shortcut |
| Diagnostics logger | PASS | Writes diagnostic log |
| Launch from outside repository | PASS | Works from any directory |
| Launch from path with spaces | PASS | "D:\HCU CQ\" path handled |
| Missing executable error | PASS | Clear error message with pause |
| Qt DLL independence | PASS | No dependency on dev machine Qt |

## CLI Deployment Testing

| Command | Result |
|---------|--------|
| hsa-uq-cli.exe run | PASS |
| hsa-uq-cli.exe validate | PASS |
| hsa-uq-cli.exe verify | PASS |
| hsa-uq-cli.exe info | PASS |
| hsa-uq-cli.exe fea status | PASS |
| hsa-uq-cli.exe fea run | PASS |
| hsa-uq-cli.exe fea parse | PASS |
| hsa-uq-cli.exe fea twelve-run | PASS |

## Windows Packaging Scripts

| Script | Location | Status |
|--------|----------|--------|
| Build script | scripts/windows/build.ps1 | Present |
| Test script | scripts/windows/test.ps1 | Present |
| Package script | scripts/windows/package.ps1 | Present |
| Bootstrap script | scripts/windows/bootstrap.ps1 | Present |
| Shortcut creator | scripts/windows/Create-Desktop-Shortcut.ps1 | Tested, PASS |
| Diagnostics | scripts/windows/diagnose.ps1 | Tested, PASS |

## Packaging Notes

The packaged application is fully self-contained and can run on a compatible Windows 11 machine without:
- Visual Studio or any IDE
- MSYS2/MinGW toolchain
- Qt development libraries
- Internet connection
- Developer PATH configuration

The application must be built on a machine with the MSYS2 UCRT64 toolchain, but the resulting distribution is portable.
