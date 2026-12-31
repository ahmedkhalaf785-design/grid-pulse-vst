@echo off
setlocal enabledelayedexpansion

echo ================================================================
echo   GRID PULSE VST3 Installer for FL Studio (Windows 64-bit)
echo ================================================================
echo.

set "SRC=%~dp0Grid Pulse.vst3"
set "DST=C:\Program Files\Common Files\VST3\Grid Pulse.vst3"

if not exist "%SRC%" (
    echo [ERROR] Could not find "Grid Pulse.vst3" next to this installer script.
    pause
    exit /b 1
)

:: Check for administrator privileges
net session >nul 2>&1
if %errorlevel% neq 0 (
    echo [INFO] Requesting administrator permission to install into:
    echo        C:\Program Files\Common Files\VST3\
    powershell -Command "Start-Process '%~f0' -Verb RunAs"
    exit /b
)

echo [1/2] Installing Grid Pulse.vst3 ...
if exist "%DST%" (
    rmdir /s /q "%DST%"
)
xcopy "%SRC%" "%DST%\" /E /I /Y /Q >nul
if %errorlevel% neq 0 (
    echo [ERROR] Copy failed. Please close FL Studio and try again.
    pause
    exit /b 1
)
echo [OK] Installed to: %DST%
echo.

echo [2/2] Checking FL Studio Arturia MiniLab 3 integration script...
if exist "%~dp0flstudio\patch_minilab3_flstudio.ps1" (
    choice /C YN /M "Auto-patch FL Studio MiniLab 3 script (creates .bak backup first)?"
    if !errorlevel!==1 (
        powershell -ExecutionPolicy Bypass -File "%~dp0flstudio\patch_minilab3_flstudio.ps1"
    )
)

echo.
echo ================================================================
echo   NEXT STEPS IN FL STUDIO:
echo   1. Open FL Studio ^> Options ^> Manage plugins ^> Find installed plugins
echo   2. Locate "Grid Pulse" and add it to the Channel Rack!
echo   3. Connect Arturia MiniLab 3 (Shift + Pad 3 for DAW or Arturia mode)
echo   4. Twisting Knobs 1-8 and Faders 1-4 controls Grid Pulse instantly!
echo   5. Right-click ANY knob inside Grid Pulse to custom MIDI Learn.
echo ================================================================
echo.
pause
