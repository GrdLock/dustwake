@echo off
setlocal EnableExtensions
pushd "%~dp0"
set "ROOT=%CD%"
set "PROJECT=%ROOT%\Dustwake.uproject"
set "ENGINE=%ProgramFiles%\Epic Games\UE_5.8\Engine"
if defined DUSTWAKE_UE set "ENGINE=%DUSTWAKE_UE%\Engine"
if not exist "%ENGINE%\Binaries\Win64\UnrealEditor.exe" goto missing
if not exist "Content\Circuit\Caldera.bin" goto missingdata
for %%F in (Content\Circuit\Caldera.bin Content\Circuit\*.wav Content\Circuit\*.dwpreview Content\Surfaces\*.uasset) do if %%~zF LSS 256 goto missingdata
for %%I in (0 1 2 3 4 5 6 7 8 9) do (
    if not exist "Content\Surfaces\M_DW%%I.uasset" goto missingdata
    if not exist "Content\Circuit\Tour0%%I.dwpreview" goto missingdata
)
for %%I in (Alloy AlloyN Dune DuneN Enamel EnamelN Mesa MesaN Plume) do if not exist "Content\Surfaces\T_%%I.uasset" goto missingdata
for %%I in (Afterburn Ignition) do if not exist "Content\Circuit\%%I.wav" goto missingdata
if /I "%~1"=="rebuild" goto build
if not exist "Binaries\Win64\UnrealEditor-Dustwake.dll" goto build
if not exist "Binaries\Win64\UnrealEditor.modules" goto build
goto surfaces
:build
echo Compiling Dustwake for Unreal Engine 5.8 ...
call "%ENGINE%\Build\BatchFiles\Build.bat" DustwakeEditor Win64 Development -Project="%PROJECT%" -WaitMutex -NoHotReloadFromIDE
if errorlevel 1 goto failed
:surfaces
if not exist "Saved\Logs" mkdir "Saved\Logs"
:play
echo Starting Dustwake ...
"%ENGINE%\Binaries\Win64\UnrealEditor.exe" "%PROJECT%" "/Engine/Maps/Entry?game=/Script/Dustwake.DustGameMode" -game -nosplash -windowed -ResX=1600 -ResY=900 -ForceRes -NoLiveCoding -abslog="%ROOT%\Saved\Logs\DustwakeGame.log"
if errorlevel 1 goto failed
if not exist "Saved\Logs\DustwakeGame.log" goto failed
popd
exit /b 0
:missing
echo Unreal Engine 5.8 could not be found. Set DUSTWAKE_UE to its UE_5.8 folder.
goto failed
:missingdata
echo Incomplete game assets. Run git lfs pull in the project root.
:failed
echo Dustwake could not start. Check Saved\Logs. Run Play.cmd rebuild to recompile for a different 5.8 installation.
pause
popd
exit /b 1
