@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "STN_PROJECT=%~dp0StealTheNoise.uproject"
set "STN_ENGINE=%~1"
if not defined STN_ENGINE set "STN_ENGINE=%ProgramFiles%\Epic Games\UE_5.9"
set "STN_BUILD=%STN_ENGINE%\Engine\Build\BatchFiles\Build.bat"
set "STN_EDITOR=%STN_ENGINE%\Engine\Binaries\Win64\UnrealEditor.exe"
set "STN_CMD=%STN_ENGINE%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
set "STN_LOG=%~dp0Saved\Logs\HotelMaterials.log"
if not exist "%STN_PROJECT%" goto project_error
if not exist "%~dp0Tools\Hotel\build_materials.py" goto project_error
if not exist "%STN_BUILD%" goto engine_error
if not exist "%STN_EDITOR%" goto engine_error
if not exist "%STN_CMD%" goto engine_error

echo Checking the installed engine and project versions...
powershell.exe -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $v=Get-Content -LiteralPath (Join-Path $env:STN_ENGINE 'Engine\Build\Build.version') -Raw | ConvertFrom-Json; $p=Get-Content -LiteralPath $env:STN_PROJECT -Raw | ConvertFrom-Json; if ($v.MajorVersion -ne 5 -or $v.MinorVersion -ne 9 -or $p.EngineAssociation -ne '5.9') {exit 1}"
if errorlevel 1 goto engine_error

echo Building Steal the Noise for the Unreal 5.9 editor...
call "%STN_BUILD%" StealTheNoiseEditor Win64 Development -Project="%STN_PROJECT%" -WaitMutex -NoHotReloadFromIDE
if errorlevel 1 goto build_error
if not exist "%~dp0Saved\Logs" mkdir "%~dp0Saved\Logs"
if not exist "%~dp0Saved\Logs" goto project_error
echo Generating the eleven hotel materials...
"%STN_CMD%" "%STN_PROJECT%" -run=pythonscript -script="%~dp0Tools\Hotel\build_materials.py" -abslog="%STN_LOG%" -unattended -nop4 -nosplash
if errorlevel 1 goto material_error
findstr /L /C:"STN_FINISHES_SAVED=11" "%STN_LOG%" >nul
if errorlevel 1 goto material_error
for %%M in (Walnut DarkOak Limestone Pietra Bronze LiftSteel Carpet WoolBorder Enamel Linen Plaster) do (
    if not exist "%~dp0Content\Hotel\Finishes\M_NS_%%M.uasset" goto material_error
)
if /I "%~2"=="--build-only" exit /b 0
echo In the Play menu choose New Editor Window, 2 players and Play As Listen Server.
start "" "%STN_EDITOR%" "%STN_PROJECT%"
if errorlevel 1 goto build_error
exit /b 0

:project_error
echo Extract the entire project ZIP to a writable folder and run Playtest.cmd there.
goto failed
:engine_error
echo Could not verify the UE 5.9 installation. Checked "%STN_ENGINE%".
echo For a custom location run Playtest.cmd "D:\Epic Games\UE_5.9"
goto failed
:build_error
echo Check the first compiler error above and the C++ requirements in README.md.
echo UnrealBuildTool log: "%LOCALAPPDATA%\UnrealBuildTool\Log.txt"
goto failed
:material_error
echo The hotel finishes could not be verified. Check "%STN_LOG%".
:failed
if /I not "%~2"=="--build-only" pause
exit /b 1
