# HSA-UQ Windows packaging script
# Creates a reproducible release package:
#   desktop executable, CLI executable, runtime libraries, Qt plugins,
#   resources, example datasets, example configuration, HTML report example,
#   installation and execution instructions.
# Run: .\scripts\windows\package.ps1

$ErrorActionPreference = "Stop"
$ProgressPreference = "SilentlyContinue"

$root = Resolve-Path -LiteralPath (Join-Path $PSScriptRoot "..\..")
$buildDir = Join-Path $root "build\release"
$pkgRoot = Join-Path $root "release\hsa-uq-1.0.0"
$pkgBin = Join-Path $pkgRoot "bin"
$pkgLib = Join-Path $pkgRoot "lib"
$pkgPlugins = Join-Path $pkgRoot "plugins"
$pkgResources = Join-Path $pkgRoot "resources"
$pkgExamples = Join-Path $pkgRoot "examples"
$pkgDatasets = Join-Path $pkgRoot "datasets"
$pkgSchemas = Join-Path $pkgRoot "schemas"
$pkgReports = Join-Path $pkgRoot "reports"

Write-Host "=== HSA-UQ package ===" -ForegroundColor Cyan
Write-Host "Package root: $pkgRoot"

# Clean previous package
if (Test-Path -LiteralPath $pkgRoot) { Remove-Item -LiteralPath $pkgRoot -Recurse -Force }
New-Item -ItemType Directory -Force -Path $pkgBin, $pkgLib, $pkgPlugins, $pkgResources, `
    $pkgExamples, $pkgDatasets, $pkgSchemas, $pkgReports | Out-Null

# Require build
$cliExe = Join-Path $buildDir "bin\hsa-uq-cli.exe"
$guiExe = Join-Path $buildDir "bin\hsa-uq-desktop.exe"
if (-not (Test-Path -LiteralPath $cliExe)) {
    Write-Error "CLI not found. Run .\scripts\windows\build.ps1 first."
    exit 1
}
if (-not (Test-Path -LiteralPath $guiExe)) {
    Write-Error "GUI not found. Run .\scripts\windows\build.ps1 first."
    exit 1
}

# Copy executables
Copy-Item -LiteralPath $cliExe -Destination $pkgBin -Force
Copy-Item -LiteralPath $guiExe -Destination $pkgBin -Force
Write-Host "Copied executables."

# Locate MSYS2 ucrt64 for runtime DLLs
$msysRoot = "D:\msys\ucrt64"
if (-not (Test-Path -LiteralPath $msysRoot)) {
    $msysRoot = "C:\msys64\ucrt64"
}
if (-not (Test-Path -LiteralPath $msysRoot)) {
    Write-Error "MSYS2 ucrt64 not found; cannot collect runtime DLLs."
    exit 1
}

# Copy runtime DLLs next to executables
$runtimeDlls = @(
    "libstdc++-6.dll",
    "libgcc_s_seh-1.dll",
    "libwinpthread-1.dll"
)
foreach ($dll in $runtimeDlls) {
    $src = Join-Path $msysRoot "bin\$dll"
    if (Test-Path -LiteralPath $src) {
        Copy-Item -LiteralPath $src -Destination $pkgBin -Force
        Write-Host "  [OK] $dll"
    } else {
        Write-Warning "  [MISSING] $dll"
    }
}

# Copy Qt DLLs
$qtDlls = Get-ChildItem -LiteralPath (Join-Path $msysRoot "bin") -Filter "Qt6*dll" -ErrorAction SilentlyContinue
foreach ($dll in $qtDlls) {
    Copy-Item -LiteralPath $dll.FullName -Destination $pkgBin -Force
    Write-Host "  [OK] $($dll.Name)"
}

# Copy Qt plugins (platforms, styles)
# Locate Qt plugins (real DLLs live under share\qt6\plugins on this toolchain).
$qtPluginsSrc = Join-Path $msysRoot "share\qt6\plugins"
if (-not (Test-Path -LiteralPath $qtPluginsSrc)) {
    $qtPluginsSrc = Join-Path $msysRoot "qt6\plugins"
}
if (Test-Path -LiteralPath $qtPluginsSrc) {
    # Copy plugins next to the executable so Qt finds them (appDir/plugins).
    $pkgBinPlugins = Join-Path $pkgBin "plugins"
    foreach ($plugin in Get-ChildItem -LiteralPath $qtPluginsSrc -Directory) {
        $dst = Join-Path $pkgBinPlugins $plugin.Name
        Copy-Item -LiteralPath $plugin.FullName -Destination $dst -Recurse -Force
        Write-Host "  [OK] plugin $($plugin.Name)"
    }
    # qt.conf so the launcher locates plugins and resources reliably.
    @"
[Paths]
Plugins=plugins
"@ | Out-File -FilePath (Join-Path $pkgBin "qt.conf") -Encoding utf8
    Write-Host "  [OK] qt.conf written"
} else {
    Write-Warning "Qt plugins directory not found; GUI may lack platform plugins."
}

# Copy resources
$resSrc = Join-Path $root "resources"
if (Test-Path -LiteralPath $resSrc) {
    foreach ($item in Get-ChildItem -LiteralPath $resSrc -Force) {
        Copy-Item -LiteralPath $item.FullName -Destination $pkgResources -Recurse -Force
    }
    Write-Host "Copied resources."
}

# Copy examples
$exSrc = Join-Path $root "examples"
if (Test-Path -LiteralPath $exSrc) {
    foreach ($item in Get-ChildItem -LiteralPath $exSrc -Force) {
        Copy-Item -LiteralPath $item.FullName -Destination $pkgExamples -Recurse -Force
    }
    Write-Host "Copied examples."
}

# Copy datasets
$dsSrc = Join-Path $root "datasets"
if (Test-Path -LiteralPath $dsSrc) {
    foreach ($item in Get-ChildItem -LiteralPath $dsSrc -Force) {
        Copy-Item -LiteralPath $item.FullName -Destination $pkgDatasets -Recurse -Force
    }
    Write-Host "Copied datasets."
}

# Copy schemas
$scSrc = Join-Path $root "schemas"
if (Test-Path -LiteralPath $scSrc) {
    foreach ($item in Get-ChildItem -LiteralPath $scSrc -Force) {
        Copy-Item -LiteralPath $item.FullName -Destination $pkgSchemas -Recurse -Force
    }
    Write-Host "Copied schemas."
}

# Generate an example HTML report from the demo assessment
$reportOut = Join-Path $pkgReports "demo-001"
if (Test-Path -LiteralPath $cliExe) {
    $plotlySrc = Join-Path $pkgResources "web\plotly.min.js"
    if (Test-Path -LiteralPath $plotlySrc) {
        $demoConfig = Join-Path $pkgExamples "demo\assessment.json"
        & $cliExe run $demoConfig --out $reportOut --plotly $plotlySrc
        if ($LASTEXITCODE -eq 0) {
            Write-Host "Generated example HTML report at $reportOut"
        } else {
            Write-Warning "Example report generation skipped (CLI returned $LASTEXITCODE)."
        }
    } else {
        Write-Warning "plotly.min.js not found in packaged resources; skipping example report."
    }
}

# Installation instructions
$installMd = @"
# HSA-UQ 1.0.0 — Installation

## Contents
- bin/          hsa-uq-cli.exe, hsa-uq-desktop.exe + runtime DLLs
- lib/          (reserved)
- plugins/      Qt plugins
- resources/    icons, Plotly.js, license
- examples/     Example assessment configuration
- datasets/     Example stress-history CSV
- schemas/      Versioned JSON input schema
- reports/      Example HTML report

## Requirements
- Windows 10/11
- The bundled DLLs in bin/ make the package self-contained; no MSYS2 installation is required to run.

## Run the desktop GUI
    bin\hsa-uq-desktop.exe

## Run the CLI
    bin\hsa-uq-cli.exe info
    bin\hsa-uq-cli.exe verify
    bin\hsa-uq-cli.exe validate examples/demo/assessment.json
    bin\hsa-uq-cli.exe run examples/demo/assessment.json --out reports/demo

## Notes
- The demonstration data are synthetic and labelled as such; they are not FEA or experimental results.
- Reports open offline (Plotly.js is bundled in resources/web/plotly.min.js).
- Use your browser's print function to save reports as PDF.

"@
$installMd | Out-File -FilePath (Join-Path $pkgRoot "INSTALL.md") -Encoding utf8

# Execution instructions
$execMd = @"
# HSA-UQ — Execution

## Desktop (recommended)
Launch bin\hsa-uq-desktop.exe. Use the Overview screen to start a new assessment,
import a CSV dataset, configure the assessment, run it, view results and generate
a report.

## CLI
See INSTALL.md for CLI commands.

## Report
Open reports/demo-001/report.html in any browser (offline). Print to PDF if desired.

"@
$execMd | Out-File -FilePath (Join-Path $pkgRoot "EXECUTE.md") -Encoding utf8

Write-Host "`n=== Package complete ===" -ForegroundColor Green
Write-Host "Package root: $pkgRoot"
