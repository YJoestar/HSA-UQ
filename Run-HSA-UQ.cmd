@echo off
setlocal EnableExtensions

:: ========================================================================
:: HSA-UQ - One-click launcher for the Qt 6 desktop GUI
:: ========================================================================
:: Launches hsa-uq-desktop.exe (the Qt GUI), NOT hsa-uq-cli.exe.
::
:: - Locates the executable automatically relative to this launcher.
:: - Prefers the fresh build output over the packaged distribution.
:: - Sets the working directory to the launcher location so resources,
::   configurations, translations and assets load correctly.
:: - Preserves any command-line arguments.
:: - Keeps the console open only on error so the message is readable.
:: ========================================================================

set "LAUNCHER_DIR=%~dp0"

set "BUILD_EXE=%LAUNCHER_DIR%build\release\bin\hsa-uq-desktop.exe"
set "DIST_EXE=%LAUNCHER_DIR%dist\HSA-UQ\hsa-uq-desktop.exe"

set "SELECTED_EXE="

:: Prefer the newest valid build: the freshly built executable takes
:: precedence over the packaged distribution.
if exist "%BUILD_EXE%" (
    set "SELECTED_EXE=%BUILD_EXE%"
) else if exist "%DIST_EXE%" (
    set "SELECTED_EXE=%DIST_EXE%"
)

if not defined SELECTED_EXE (
    echo.
    echo ========================================================================
    echo HSA-UQ launcher - executable not found
    echo ========================================================================
    echo.
    echo Neither of the following executables exists:
    echo   %BUILD_EXE%
    echo   %DIST_EXE%
    echo.
    echo Build the application first, then re-run this launcher:
    echo.
    echo     PowerShell -ExecutionPolicy Bypass -File scripts\windows\build.ps1
    echo.
    echo Optionally create a portable package:
    echo     PowerShell -ExecutionPolicy Bypass -File scripts\windows\package.ps1
    echo.
    echo After building, double-click this launcher again.
    echo.
    pause
    exit /b 1
)

:: Set working directory to the launcher location so resources, configurations,
:: translations and assets load correctly regardless of where launched from.
cd /d "%LAUNCHER_DIR%"

:: Launch the desktop GUI. `start` detaches so this console closes immediately
:: and does not linger while the application runs. Arguments are forwarded.
start "" "%SELECTED_EXE%" %*
exit /b 0
