@echo off
setlocal enabledelayedexpansion

title NACHTVOX Windows Build
cd /d "%~dp0"

echo ==================================================
echo   NACHTVOX - Windows Release Build ^(VST3 + App^)
echo ==================================================
echo.

where cmake >nul 2>&1
if errorlevel 1 (
    echo [FEHLER] CMake wurde nicht gefunden.
    echo Installiere CMake ueber winget oder von https://cmake.org/download/
    echo   winget install Kitware.CMake
    echo.
    goto :fail
)

echo [OK] CMake gefunden:
cmake --version | findstr /b /c:"cmake version"
echo.

set "HAS_MSVC=0"
where cl.exe >nul 2>&1
if not errorlevel 1 (
    set "HAS_MSVC=1"
)

if "!HAS_MSVC!"=="0" (
    set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
    if exist "!VSWHERE!" (
        for /f "usebackq tokens=*" %%i in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
            set "VS_PATH=%%i"
            set "HAS_MSVC=1"
        )
    )
)

if "!HAS_MSVC!"=="0" (
    echo [FEHLER] Kein Visual Studio / MSVC C++-Compiler gefunden.
    echo Installiere Visual Studio 2022 Community oder die Build Tools mit der
    echo Workload "Desktopentwicklung mit C++":
    echo   https://visualstudio.microsoft.com/de/downloads/
    echo.
    goto :fail
)

echo [OK] Visual Studio / MSVC gefunden.
echo.

echo [1/2] Konfiguriere CMake ^(Release, x64^)...
cmake -B build -A x64 -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 (
    echo.
    echo [FEHLER] CMake-Konfiguration fehlgeschlagen.
    goto :fail
)

echo.
echo [2/2] Baue NACHTVOX_VST3 und NACHTVOX_Standalone...
cmake --build build --config Release --target NACHTVOX_VST3 NACHTVOX_Standalone --parallel
if errorlevel 1 (
    echo.
    echo [FEHLER] Kompilierung fehlgeschlagen.
    goto :fail
)

set "VST3_PATH="
if exist "%CD%\build\NACHTVOX_artefacts\Release\VST3\NACHTVOX.vst3" (
    set "VST3_PATH=%CD%\build\NACHTVOX_artefacts\Release\VST3\NACHTVOX.vst3"
) else (
    for /d /r "%CD%\build" %%D in (NACHTVOX.vst3) do (
        if not defined VST3_PATH set "VST3_PATH=%%D"
    )
)

set "APP_PATH="
if exist "%CD%\build\NACHTVOX_artefacts\Release\Standalone\NACHTVOX.exe" (
    set "APP_PATH=%CD%\build\NACHTVOX_artefacts\Release\Standalone\NACHTVOX.exe"
) else (
    for /r "%CD%\build" %%F in (NACHTVOX.exe) do (
        if not defined APP_PATH set "APP_PATH=%%F"
    )
)

echo.
echo ==================================================
echo   Build erfolgreich abgeschlossen!
echo ==================================================
echo.

if defined VST3_PATH (
    echo VST3-Bundle:
    echo   !VST3_PATH!
    echo.
    echo Installation in deinen VST3-Ordner ^(als Administrator ausfuehren^):
    echo   xcopy /E /I /Y "!VST3_PATH!" "C:\Program Files\Common Files\VST3\NACHTVOX.vst3"
    echo.
    echo Oder kopiere den gesamten Ordner "NACHTVOX.vst3" manuell nach:
    echo   C:\Program Files\Common Files\VST3\
) else (
    echo [HINWEIS] NACHTVOX.vst3 wurde nicht im erwarteten Ordner gefunden.
    echo Pruefe den Inhalt von: %CD%\build\NACHTVOX_artefacts
)

if defined APP_PATH (
    echo.
    echo Standalone-App:
    echo   !APP_PATH!
)

echo.
echo Danach in deiner DAW ^(FL Studio, Ableton, Cubase, Reaper^) Plugins neu scannen.
echo.
pause
exit /b 0

:fail
pause
exit /b 1
