# HSA-UQ Windows bootstrap script
# Prepares the development environment (MSYS2-based) and verifies required tools.
# Run: .\scripts\windows\bootstrap.ps1

$ErrorActionPreference = "Stop"
$ProgressPreference = "SilentlyContinue"

Write-Host "=== HSA-UQ Windows bootstrap ===" -ForegroundColor Cyan

# Locate MSYS2 ucrt64
$msysCandidates = @(
    "D:\msys\ucrt64",
    "C:\msys64\ucrt64",
    "${env:CHOCOLATEY_INSTALL}\msys2\ucrt64"
)
$msysRoot = $null
foreach ($c in $msysCandidates) {
    if (Test-Path -LiteralPath $c) { $msysRoot = $c; break }
}

if (-not $msysRoot) {
    Write-Warning "MSYS2 ucrt64 not found at default locations."
    Write-Host "Install MSYS2 (https://www.msys2.org/) then run:"
    Write-Host "  pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake"
    Write-Host "  pacman -S mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-qt6-base"
    Write-Host "  pacman -S mingw-w64-ucrt-x86_64-qt6-svg mingw-w64-ucrt-x86_64-googletest"
    Write-Host "  pacman -S mingw-w64-ucrt-x86_64-cli11 git"
    exit 1
}

Write-Host "MSYS2 root: $msysRoot" -ForegroundColor Green

# Verify required tools
$tools = @("g++.exe", "gcc.exe", "cmake.exe", "ninja.exe", "qmake6.exe", "git.exe")
$missing = $null
foreach ($t in $tools) {
    $path = Join-Path $msysRoot "bin\$t"
    if (Test-Path -LiteralPath $path) {
        Write-Host "  [OK] $t"
    } else {
        Write-Warning "  [MISSING] $t"
        $missing = $true
    }
}

if ($missing) {
    Write-Warning "Some tools are missing. Install them with pacman in the MSYS2 ucrt64 shell."
    exit 1
}

# Verify Qt6 cmake config
$qtCmake = Join-Path $msysRoot "lib\cmake\Qt6"
if (Test-Path -LiteralPath $qtCmake) {
    Write-Host "  [OK] Qt6 CMake config"
} else {
    Write-Warning "  [MISSING] Qt6 CMake config"
    $missing = $true
}

# Verify GTest cmake config
$gtestCmake = Join-Path $msysRoot "lib\cmake\GTest"
if (Test-Path -LiteralPath $gtestCmake) {
    Write-Host "  [OK] GTest CMake config"
} else {
    Write-Warning "  [MISSING] GTest CMake config"
    $missing = $true
}

if ($missing) { exit 1 }

Write-Host "=== Bootstrap complete. Environment ready. ===" -ForegroundColor Green
Write-Host "Next: .\scripts\windows\build.ps1"
