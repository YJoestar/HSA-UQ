# HSA-UQ Windows test script
# Runs the complete core verification suite.
# Run: .\scripts\windows\test.ps1

$ErrorActionPreference = "Stop"

$root = Resolve-Path -LiteralPath (Join-Path $PSScriptRoot "..\..")

# Prefer the preset build dir; fall back to existing build/test
$candidates = @(
    Join-Path $root "build\release\bin\hsa-uq-tests.exe",
    Join-Path $root "build\test\bin\hsa-uq-tests.exe"
)
$testExe = $null
foreach ($c in $candidates) {
    if (Test-Path -LiteralPath $c) { $testExe = $c; break }
}

if (-not $testExe) {
    Write-Error "Test executable not found. Run .\scripts\windows\build.ps1 first."
    exit 1
}

Write-Host "=== HSA-UQ test suite ===" -ForegroundColor Cyan
Write-Host "Test executable: $testExe"

& $testExe

if ($LASTEXITCODE -ne 0) {
    Write-Error "Test suite failed with exit code $LASTEXITCODE"
    exit $LASTEXITCODE
}

Write-Host "`n=== All tests passed ===" -ForegroundColor Green
