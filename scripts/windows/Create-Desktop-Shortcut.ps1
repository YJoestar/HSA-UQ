# HSA-UQ - Create desktop shortcut
# Creates a Windows desktop shortcut named "HSA-UQ - Hot-Spot Analysis"
# pointing to the one-click launcher (Run-HSA-UQ.cmd) at the repository root.
# No administrator privileges required.
#
# Run: .\scripts\windows\Create-Desktop-Shortcut.ps1

$ErrorActionPreference = "Stop"
$ProgressPreference = "SilentlyContinue"

# Walk up from the script's directory to locate the repository root
# (the directory that contains Run-HSA-UQ.cmd).
$scriptDir = Split-Path -Parent $PSScriptRoot
$root = $null
$probe = $scriptDir
for ($i = 0; $i -lt 6; $i++) {
    if (Test-Path -LiteralPath (Join-Path $probe "Run-HSA-UQ.cmd")) {
        $root = $probe
        break
    }
    $parent = Split-Path -Parent $probe
    if ($parent -eq $probe) { break }
    $probe = $parent
}

if (-not $root) {
    Write-Error "Could not locate the HSA-UQ repository root (Run-HSA-UQ.cmd not found)."
    exit 1
}

$launcher = Join-Path $root "Run-HSA-UQ.cmd"
$buildExe = Join-Path $root "build\release\bin\hsa-uq-desktop.exe"
$distExe  = Join-Path $root "dist\HSA-UQ\hsa-uq-desktop.exe"

# Prefer the launcher as the target (it locates the newest valid executable).
# Fall back to the packaged executable, then the build executable.
if (Test-Path -LiteralPath $launcher) {
    $target = $launcher
    $workingDir = $root
} elseif (Test-Path -LiteralPath $distExe) {
    $target = $distExe
    $workingDir = Split-Path -Parent $distExe
} elseif (Test-Path -LiteralPath $buildExe) {
    $target = $buildExe
    $workingDir = Split-Path -Parent $buildExe
} else {
    Write-Error "No HSA-UQ executable or launcher found. Run build.ps1 or package.ps1 first."
    exit 1
}

# Icon: use the desktop executable if present (carries the program icon),
# otherwise fall back to the launcher.
if (Test-Path -LiteralPath $distExe) { $icon = $distExe }
elseif (Test-Path -LiteralPath $buildExe) { $icon = $buildExe }
else { $icon = $target }

$emDash = [char]0x2014
$shortcutName = "HSA-UQ" + $emDash + " Hot-Spot Analysis.lnk"

# Try the legacy desktop folder first (the OneDrive-synced DesktopDirectory
# folder is known to fail WScript.Shell Save() on some machines).
$candidateDesktops = @(
    Join-Path ([Environment]::GetFolderPath("UserProfile")) "Desktop"
    [Environment]::GetFolderPath("Desktop")
    [Environment]::GetFolderPath("DesktopDirectory")
)
$desktop = $null
foreach ($c in $candidateDesktops) {
    if ($c -and (Test-Path -LiteralPath $c)) { $desktop = $c; break }
}
if (-not $desktop) {
    Write-Error "No writable desktop folder found."
    exit 1
}
$shortcutPath = Join-Path $desktop $shortcutName

$shell = New-Object -ComObject WScript.Shell
$shortcut = $shell.CreateShortcut($shortcutPath)
$shortcut.TargetPath = $target
$shortcut.WorkingDirectory = $workingDir
$shortcut.IconLocation = "$icon,0"
$shortcut.Description = "HSA-UQ - Hot-Spot Analysis with Uncertainty Quantification (Qt 6 desktop GUI)"
try {
    $shortcut.Save()
} catch {
    Write-Error "Failed to save desktop shortcut to '$shortcutPath': $($_.Exception.Message)"
    exit 1
}

Write-Host "Desktop shortcut created:" -ForegroundColor Green
Write-Host "  $shortcutPath" -ForegroundColor Cyan
Write-Host "  Target: $target" -ForegroundColor Cyan
Write-Host "  Working directory: $workingDir" -ForegroundColor Cyan
