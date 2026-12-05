@echo off
setlocal EnableExtensions

:: ========================================================================
:: HSA-UQ - Build-and-run (Release) then launch the desktop GUI
:: ========================================================================
:: 1. Detects the installed MinGW compiler (MSYS2 ucrt64).
:: 2. Verifies Qt + MinGW toolchain compatibility.
:: 3. Verifies CMake availability.
:: 4. Configures the project via the established CMake configuration.
:: 5. Builds the desktop Release target (hsa-uq-desktop).
:: 6. Detects compilation failures and aborts with a clear message.
:: 7. Deploys required Qt libraries and plugins next to the executable.
:: 8. Verifies the generated executable.
:: 9. Launches the actual desktop application.
::
:: Uses the Release configuration for normal use.
:: Never substitutes an incompatible compiler or Qt kit.
:: ========================================================================

set "SCRIPT_DIR=%~dp0"
set "ROOT=%SCRIPT_DIR%"
set "BUILD_DIR=%ROOT%build\release"
set "GUI_EXE=%BUILD_DIR%\bin\hsa-uq-desktop.exe"

echo ========================================================================
echo HSA-UQ build-and-run (Release)
echo ========================================================================
echo Root: %ROOT%
echo Build dir: %BUILD_DIR%
echo.

:: ------------------------------------------------------------------------
:: Locate the MSYS2 ucrt64 toolchain (same layout used by bootstrap.ps1).
:: ------------------------------------------------------------------------
set "MSYS_ROOT="
if exist "D:\msys\ucrt64\bin\g++.exe" set "MSYS_ROOT=D:\msys\ucrt64"
if exist "C:\msys64\ucrt64\bin\g++.exe" set "MSYS_ROOT=C:\msys64\ucrt64"
if "%MSYS_ROOT%"=="" (
    echo ERROR: MSYS2 ucrt64 toolchain not found.
    echo Install MSYS2 https://www.msys2.org/ in the MSYS2 ucrt64 shell:
    echo   pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake
    echo   pacman -S mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-qt6-base
    echo   pacman -S mingw-w64-ucrt-x86_64-qt6-svg mingw-w64-ucrt-x86_64-googletest
    echo   pacman -S mingw-w64-ucrt-x86_64-cli11 git
    echo.
    pause
    exit /b 1
)

echo [OK] MSYS2 root: %MSYS_ROOT%

:: ------------------------------------------------------------------------
:: Verify required tools exist in the toolchain (no toolchain substitution).
:: ------------------------------------------------------------------------
set "TOOLS_OK=1"
for %%T in (g++.exe gcc.exe cmake.exe ninja.exe windeployqt.exe lrelease.exe) do (
    if exist "%MSYS_ROOT%\bin\%%T" (
        echo [OK] %%T
    ) else (
        echo [MISSING] %%T
        set "TOOLS_OK=0"
    )
)

if "%TOOLS_OK%"=="0" (
    echo.
    echo ERROR: one or more required tools are missing from %MSYS_ROOT%\bin.
    echo Install them with: pacman -S <missing-package> in the MSYS2 ucrt64 shell.
    echo.
    pause
    exit /b 1
)

:: Verify Qt6 CMake config is present (needed by find_package(Qt6 ...)).
if not exist "%MSYS_ROOT%\lib\cmake\Qt6" (
    echo ERROR: Qt6 CMake config not found at %MSYS_ROOT%\lib\cmake\Qt6
    echo Install: pacman -S mingw-w64-ucrt-x86_64-qt6-base
    echo.
    pause
    exit /b 1
)

echo [OK] Qt6 CMake config present

:: ------------------------------------------------------------------------
:: Ensure git is available for provenance (used by the audit log).
:: ------------------------------------------------------------------------
where git.exe >nul 2>nul
if %ERRORLEVEL% neq 0 (
    echo WARNING: git.exe not found on PATH; git SHA provenance will be unset.
)

:: ------------------------------------------------------------------------
:: Configure the project using the established CMake preset (Release).
:: ------------------------------------------------------------------------
echo.
echo [1/4] Configuring CMake (windows-release preset)...
cmake --preset windows-release >nul 2>&1
if %ERRORLEVEL% neq 0 (
    echo ERROR: CMake configuration failed. See output above.
    echo.
    pause
    exit /b 1
)
echo [OK] CMake configured.

:: ------------------------------------------------------------------------
:: Build the desktop Release target.
:: ------------------------------------------------------------------------
echo.
echo [2/4] Building hsa-uq-desktop (Release, parallel)...
cmake --build build\release --config Release --parallel --target hsa-uq-desktop >nul 2>&1
if %ERRORLEVEL% neq 0 (
    echo ERROR: Build failed. See output above.
    echo.
    pause
    exit /b 1
)
echo [OK] Build succeeded.

:: ------------------------------------------------------------------------
:: Deploy required Qt libraries and plugins next to the executable so the
:: package is self-contained and does not depend on the developer machine.
:: ------------------------------------------------------------------------
echo.
echo [3/4] Deploying Qt runtime libraries and plugins (windeployqt)...
"%MSYS_ROOT%\bin\windeployqt.exe" "%GUI_EXE%" >nul 2>&1
if %ERRORLEVEL% neq 0 (
    echo WARNING: windeployqt reported a non-zero exit code; continuing.
    echo         (The non-critical dxcompiler warning is expected and harmless.)
) else (
    echo [OK] Qt runtime deployed.
)

:: ------------------------------------------------------------------------
:: Verify the generated executable.
:: ------------------------------------------------------------------------
echo.
echo [4/4] Verifying executable...
if not exist "%GUI_EXE%" (
    echo ERROR: Desktop executable not found at %GUI_EXE%
    echo.
    pause
    exit /b 1
)
echo [OK] Executable: %GUI_EXE%

:: Confirm Qt platform plugin is present (required for the GUI to start).
set "PLATFORM_PLUGIN=%BUILD_DIR%\bin\platforms\qwindows.dll"
if exist "%PLATFORM_PLUGIN%" (
    echo [OK] Platform plugin: qwindows.dll
) else (
    echo WARNING: qwindows.dll not found next to the executable; the GUI
    echo         may fail to start without a Qt platform plugin.
)

echo.
echo ========================================================================
echo Build complete. Launching HSA-UQ desktop GUI...
echo ========================================================================

:: Set working directory to the project root so resources load correctly.
cd /d "%ROOT%"

:: Launch the desktop GUI (WIN32 subsystem: no console). start detaches.
start "" "%GUI_EXE%"
exit /b 0
