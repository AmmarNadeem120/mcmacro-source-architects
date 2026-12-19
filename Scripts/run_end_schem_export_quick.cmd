@echo off
setlocal
cd /d "%~dp0..\MCP-Reborn-1.21"
call gradlew.bat exportMCMacroVanillaExamples ^
  -PmcmacroSeed=12345 ^
  -PmcmacroOut=../MCMacro/schems/vanilla_examples ^
  -PmcmacroRunDir=run_mcmacro_vanilla_examples_end_full_capture ^
  -PmcmacroOnly=end ^
  --console=plain
exit /b %errorlevel%
