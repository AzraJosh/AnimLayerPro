@echo off
setlocal

rem ──────────────────────────────────────────────────────────────────
rem AnimLayerPro deploy
rem Copies build\lib\Release\AnimLayerPro.dll into the DAZ plugins
rem folder. Self-elevates via UAC. Double-click to run.
rem ──────────────────────────────────────────────────────────────────

set "SRC=%~dp0build\lib\Release\AnimLayerPro.dll"
set "DST=C:\Program Files\DAZ 3D\DAZStudio4\plugins\AnimLayerPro.dll"

rem Self-elevate if not running as admin
net session >nul 2>&1
if %errorLevel% neq 0 (
    echo Requesting administrator privileges...
    powershell -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)

echo.
echo === AnimLayerPro Deploy ===
echo   Source: %SRC%
echo   Dest:   %DST%
echo.

rem Check source exists
if not exist "%SRC%" (
    echo [ERROR] Source DLL not found. Run a Release build first:
    echo         cmake --build build --config Release
    echo.
    pause
    exit /b 1
)

rem Warn if DAZ is running
tasklist /FI "IMAGENAME eq DAZStudio.exe" 2>nul | find /I "DAZStudio.exe" >nul
if %errorLevel% equ 0 (
    echo [WARNING] DAZ Studio is running. Close it before deploying.
    echo           The DLL is locked by the running process.
    echo.
    pause
    exit /b 1
)

rem Copy
copy /Y "%SRC%" "%DST%" >nul
if %errorLevel% neq 0 (
    echo [ERROR] Copy failed.
    pause
    exit /b 1
)

rem Show result
echo [OK] Deployed.
for %%F in ("%DST%") do (
    echo      Size:     %%~zF bytes
    echo      Modified: %%~tF
)
echo.
echo Launch DAZ Studio to load the updated plugin.
echo.
pause
