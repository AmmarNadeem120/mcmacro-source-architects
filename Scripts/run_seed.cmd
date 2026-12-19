@echo off
setlocal EnableExtensions EnableDelayedExpansion

if "%~1"=="" goto usage
if "%~1"=="--help" goto usage
if "%~1"=="-h" goto usage

set "SEED=%~1"
shift /1

set "SCRIPT_DIR=%~dp0"
for %%I in ("%SCRIPT_DIR%.") do set "MCMACRO_DIR=%%~fI"
for %%I in ("%MCMACRO_DIR%\..") do set "MCP_DIR=%%~fI"
set "REBORN_DIR=%MCP_DIR%\MCP-Reborn-1.21"
set "EXE=%MCMACRO_DIR%\mcmacro.exe"
set "MANIFEST_DIR=%MCMACRO_DIR%\seed_manifests"

set "SAFE_SEED=%SEED%"
set "SAFE_SEED=%SAFE_SEED:-=neg_%"
set "SAFE_SEED=%SAFE_SEED:+=pos_%"
set "MANIFEST=%MANIFEST_DIR%\seed_%SAFE_SEED%.jsonl"
set "RAW_MANIFEST=%MANIFEST%.raw"
set "REFRESH_MANIFEST=0"
set "SIM_ARGS="

:parse_args
if "%~1"=="" goto run
if "%~1"=="--refresh-manifest" (
    set "REFRESH_MANIFEST=1"
    shift /1
    goto parse_args
)
if "%~1"=="--seed-manifest" (
    echo run_seed.cmd owns --seed-manifest. Pass only the seed; the verified manifest is generated automatically.
    exit /b 2
)
if "%~1"=="--seed" (
    echo run_seed.cmd owns --seed. First argument is the world seed.
    exit /b 2
)
set "SIM_ARGS=!SIM_ARGS! "%~1""
shift /1
goto parse_args

:run
if not exist "%EXE%" (
    echo mcmacro.exe not found; building...
    call "%MCMACRO_DIR%\build.bat"
    if errorlevel 1 exit /b !errorlevel!
)

if not exist "%MANIFEST_DIR%" mkdir "%MANIFEST_DIR%"

if "%REFRESH_MANIFEST%"=="1" goto build_manifest
if exist "%MANIFEST%" goto run_sim

:build_manifest
if not exist "%REBORN_DIR%\gradlew.bat" (
    echo Could not find MCP-Reborn Gradle wrapper: "%REBORN_DIR%\gradlew.bat"
    exit /b 2
)
echo Generating verified vanilla seed manifest for %SEED%...
cmd /c "cd /d "%REBORN_DIR%" && gradlew.bat exportMCMacroSeedManifestVerified -PmcmacroSeed=%SEED% -PmcmacroManifestOut=../MCMacro/seed_manifests/seed_%SAFE_SEED%.jsonl -PmcmacroRawManifestOut=../MCMacro/seed_manifests/seed_%SAFE_SEED%.jsonl.raw --console=plain"
if errorlevel 1 exit /b !errorlevel!

:run_sim
echo Using verified manifest: "%MANIFEST%"
echo Running MCMacro seed %SEED%...
"%EXE%" --seed %SEED% --seed-manifest "%MANIFEST%" %SIM_ARGS%
exit /b %errorlevel%

:usage
echo Usage:
echo   run_seed.cmd SEED [mcmacro options...]
echo.
echo Examples:
echo   run_seed.cmd -535646876083114041 --runtime-seconds 10 --quiet
echo   run_seed.cmd -535646876083114041 --jobs 16 --runtime-seconds 60 --schem-dir schems\ice_spikes
echo   run_seed.cmd -535646876083114041 --refresh-manifest --world-only --world-svg world.svg
echo   run_seed.cmd -535646876083114041 --jobs 16 --runtime-seconds 60 --export-world
echo.
echo The script generates/caches a vanilla-verified manifest automatically, then
echo runs mcmacro.exe with --seed-manifest wired in.
exit /b 2
