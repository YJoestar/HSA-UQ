# HSA-UQ Windows build script
# Configures and builds the Release configuration (core + CLI + tests + Qt GUI).
# Run: .\scripts\windows\build.ps1

$ErrorActionPreference = "Stop"

$root = Resolve-Path -LiteralPath (Join-Path $PSScriptRoot "..\..")
$buildDir = Join-Path $root "build\release"

Write-Host "=== HSA-UQ build ===" -ForegroundColor Cyan
Write-Host "Root: $root"
Write-Host "Build dir: $buildDir"

# Configure
Write-Host "`n[1/2] Configuring CMake (Release)..." -ForegroundColor Cyan
cmake -S $root -B $buildDir -G "Ninja" -DCMAKE_BUILD_TYPE=Release `
    -DHSA_UQ_BUILD_TESTS=ON -DHSA_UQ_BUILD_GUI=ON

if ($LASTEXITCODE -ne 0) { throw "CMake configure failed" }

# Build
Write-Host "`n[2/2] Building (Release, parallel)..." -ForegroundColor Cyan
cmake --build $buildDir --config Release --parallel

if ($LASTEXITCODE -ne 0) { throw "CMake build failed" }

Write-Host "`n=== Build complete ===" -ForegroundColor Green
Write-Host "CLI:      $buildDir\bin\hsa-uq-cli.exe"
Write-Host "GUI:      $buildDir\bin\hsa-uq-desktop.exe"
Write-Host "Tests:    $buildDir\bin\hsa-uq-tests.exe"
