@echo off
setlocal
set "SCRIPT_DIR=%~dp0"
for %%I in ("%SCRIPT_DIR%..") do set "REPO_DIR=%%~fI"
for %%I in ("%REPO_DIR%\..") do set "PARENT_DIR=%%~fI"
if defined MCMACRO_MCP_REBORN_DIR (
    set "REBORN_DIR=%MCMACRO_MCP_REBORN_DIR%"
) else if exist "%PARENT_DIR%\MCP-Reborn-1.21\gradlew.bat" (
    set "REBORN_DIR=%PARENT_DIR%\MCP-Reborn-1.21"
) else (
    set "REBORN_DIR=%REPO_DIR%\MCP-Reborn-1.21"
)
cd /d "%REBORN_DIR%"
call gradlew.bat exportMCMacroVanillaExamples ^
  -PmcmacroSeed=12345 ^
  "-PmcmacroOut=%REPO_DIR%\schems\vanilla_examples" ^
  -PmcmacroRunDir=run_mcmacro_vanilla_examples_end_full_capture ^
  -PmcmacroOnly=end ^
  --console=plain
exit /b %errorlevel%
