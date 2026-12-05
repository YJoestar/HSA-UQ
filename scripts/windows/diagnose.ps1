# HSA-UQ — Diagnostics
# Collects environment and dependency information and writes a diagnostic
# log under the user's application data directory. Useful for troubleshooting
# launch failures. No credentials or sensitive information are recorded.
#
# Run: .\scripts\windows\diagnose.ps1

$ErrorActionPreference = "Continue"
$ProgressPreference = "SilentlyContinue"

$logRoot = Join-Path ([Environment]::GetFolderPath("LocalApplicationData")) "HSA-UQ"
$logDir = Join-Path $logRoot "logs"
$logFile = Join-Path $logDir "diagnostics.log"
if (-not (Test-Path -LiteralPath $logDir)) { New-Item -ItemType Directory -Force -Path $logDir | Out-Null }

function Write-Log {
    param([string]$Message)
    $ts = Get-Date -Format "yyyy-MM-dd HH:mm:ss"
    "$ts  $message" | Out-File -FilePath $logFile -Append -Encoding utf8
}

function Write-Section {
    param([string]$Title)
    Write-Log ""
    Write-Log ("=" * 72)
    Write-Log $Title
    Write-Log ("=" * 72)
}

Clear-Content -LiteralPath $logFile -ErrorAction SilentlyContinue

Write-Section "HSA-UQ diagnostics"
Write-Log "Generated: $(Get-Date -Format 'yyyy-MM-ddTHH:mm:sszzz')"
Write-Log "Computer:  $env:COMPUTERNAME"
Write-Log "User:      $env:USERNAME"

Write-Section "Application location"
$root = Resolve-Path -LiteralPath (Join-Path $PSScriptRoot "..\..")
$launcher = Join-Path $root "Run-HSA-UQ.cmd"
$buildExe = Join-Path $root "build\release\bin\hsa-uq-desktop.exe"
$distExe  = Join-Path $root "dist\HSA-UQ\hsa-uq-desktop.exe"
Write-Log "Repository root: $root"
Write-Log "Launcher:        $launcher -> $(if (Test-Path $launcher) { 'present' } else { 'MISSING' })"
Write-Log "Build exe:       $buildExe -> $(if (Test-Path $buildExe) { 'present' } else { 'MISSING' })"
Write-Log "Dist exe:        $distExe  -> $(if (Test-Path $distExe) { 'present' } else { 'MISSING' })"

Write-Section "Toolchain"
$msysCandidates = @("D:\msys\ucrt64", "C:\msys64\ucrt64")
$msysRoot = $null
foreach ($c in $msysCandidates) { if (Test-Path -LiteralPath $c) { $msysRoot = $c; break } }
if ($msysRoot) {
    Write-Log "MSYS2 root: $msysRoot"
    foreach ($t in @("g++.exe","gcc.exe","cmake.exe","ninja.exe","windeployqt.exe","lrelease.exe")) {
        $p = Join-Path $msysRoot "bin\$t"
        Write-Log "  $t -> $(if (Test-Path $p) { 'present' } else { 'MISSING' })"
    }
    Write-Log "  Qt6 CMake config -> $(if (Test-Path (Join-Path $msysRoot 'lib\cmake\Qt6')) { 'present' } else { 'MISSING' })"
} else {
    Write-Log "MSYS2 root: NOT FOUND at D:\msys\ucrt64 or C:\msys64\ucrt64"
}

Write-Section "PATH tools"
foreach ($t in @("g++.exe","cmake.exe","git.exe","powershell.exe")) {
    $found = (Get-Command $t -ErrorAction SilentlyContinue)
    Write-Log "  $t -> $(if ($found) { $found.Source } else { 'not on PATH' })"
}

Write-Section "Qt runtime (next to build exe)"
if (Test-Path -LiteralPath $buildExe) {
    $dlls = @("Qt6Core.dll","Qt6Gui.dll","Qt6Widgets.dll","libstdc++-6.dll","libgcc_s_seh-1.dll","libwinpthread-1.dll")
    $binDir = Split-Path -Parent $buildExe
    foreach ($d in $dlls) {
        $p = Join-Path $binDir $d
        Write-Log "  $d -> $(if (Test-Path $p) { 'present' } else { 'MISSING' })"
    }
    $plug = Join-Path $binDir "platforms\qwindows.dll"
    Write-Log "  platforms/qwindows.dll -> $(if (Test-Path $plug) { 'present' } else { 'MISSING' })"
} else {
    Write-Log "Build exe not present; cannot check runtime DLLs."
}

Write-Section "PowerShell / .NET"
Write-Log "  PowerShell version: $($PSVersionTable.PSVersion)"
Write-Log "  CLR version:        $($PSVersionTable.CLRVersion)"
Write-Log "  Architecture:       $env:PROCESSOR_ARCHITECTURE"

Write-Section "Execution policy"
Write-Log "  $(Get-ExecutionPolicy -List | Out-String)"

Write-Log ""
Write-Log "Diagnostics complete. Log file: $logFile"
Write-Host "Diagnostic log written to:" -ForegroundColor Green
Write-Host "  $logFile" -ForegroundColor Cyan
