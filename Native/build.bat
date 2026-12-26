@echo off
setlocal EnableDelayedExpansion
set SRC=src\mcmacro.c
set PORTAL_SRC=src\portal_scan.c
set SITE_PORTAL_SRC=src\portal_scan_site.cpp
set "SITE_SRC_ROOT=..\Third Party\gaider12eye\src"
set "SITE_STRONGHOLD_SRC=%SITE_SRC_ROOT%\stronghold_generator"
set "BUILD_DIR=build"
set "BUILD_TEMP=%CD%\build\temp"

if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"
if not exist "%BUILD_TEMP%" mkdir "%BUILD_TEMP%"
set "TMP=%BUILD_TEMP%"
set "TEMP=%BUILD_TEMP%"

where cl >nul 2>nul
if not %errorlevel%==0 (
    set VSWHERE=
    set "VSWHERE_X86=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
    set "VSWHERE_X64=%ProgramFiles%\Microsoft Visual Studio\Installer\vswhere.exe"
    if exist "!VSWHERE_X86!" set "VSWHERE=!VSWHERE_X86!"
    if exist "!VSWHERE_X64!" set "VSWHERE=!VSWHERE_X64!"

    if defined VSWHERE (
        for /f "usebackq tokens=*" %%i in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%i"
        if defined VSINSTALL call "!VSINSTALL!\VC\Auxiliary\Build\vcvars64.bat" >nul
    )
)

where cl >nul 2>nul
if not errorlevel 1 (
    cl /nologo /O2 /std:c11 %SRC% /Fo:%BUILD_TEMP%\mcmacro_%RANDOM%.obj /Fe:mcmacro.exe
    if errorlevel 1 exit /b !errorlevel!
    cl /nologo /O2 /std:c11 %PORTAL_SRC% /Fo:%BUILD_TEMP%\portal_scan_%RANDOM%.obj /Fe:portal_scan.exe
    if errorlevel 1 exit /b !errorlevel!
    cl /nologo /O2 /std:c++20 /EHsc %SITE_PORTAL_SRC% ^
        "%SITE_SRC_ROOT%\lib.cpp" ^
        "%SITE_STRONGHOLD_SRC%\BoundingBox.cpp" ^
        "%SITE_STRONGHOLD_SRC%\Piece.cpp" ^
        "%SITE_STRONGHOLD_SRC%\PiecePlaceCount.cpp" ^
        "%SITE_STRONGHOLD_SRC%\PieceWeight.cpp" ^
        "%SITE_STRONGHOLD_SRC%\StrongholdGenerator.cpp" ^
        "%SITE_STRONGHOLD_SRC%\XrsrRandom.cpp" ^
        /Fo:%BUILD_TEMP%\ /Fe:portal_scan_site.exe
    exit /b !errorlevel!
)

where gcc >nul 2>nul
if not errorlevel 1 (
    gcc -O3 -march=native -flto -std=c11 %SRC% -lm -o mcmacro.exe
    if errorlevel 1 exit /b !errorlevel!
    gcc -O3 -march=native -flto -std=c11 %PORTAL_SRC% -lm -o portal_scan.exe
    if errorlevel 1 exit /b !errorlevel!
    g++ -O3 -march=native -flto -std=c++20 -pthread %SITE_PORTAL_SRC% ^
        "%SITE_SRC_ROOT%\lib.cpp" ^
        "%SITE_STRONGHOLD_SRC%\BoundingBox.cpp" ^
        "%SITE_STRONGHOLD_SRC%\Piece.cpp" ^
        "%SITE_STRONGHOLD_SRC%\PiecePlaceCount.cpp" ^
        "%SITE_STRONGHOLD_SRC%\PieceWeight.cpp" ^
        "%SITE_STRONGHOLD_SRC%\StrongholdGenerator.cpp" ^
        "%SITE_STRONGHOLD_SRC%\XrsrRandom.cpp" ^
        -lm -o portal_scan_site.exe
    exit /b !errorlevel!
)

where clang >nul 2>nul
if not errorlevel 1 (
    clang -O3 -march=native -flto -std=c11 %SRC% -lm -o mcmacro.exe
    if errorlevel 1 exit /b !errorlevel!
    clang -O3 -march=native -flto -std=c11 %PORTAL_SRC% -lm -o portal_scan.exe
    if errorlevel 1 exit /b !errorlevel!
    clang++ -O3 -march=native -flto -std=c++20 -pthread %SITE_PORTAL_SRC% ^
        "%SITE_SRC_ROOT%\lib.cpp" ^
        "%SITE_STRONGHOLD_SRC%\BoundingBox.cpp" ^
        "%SITE_STRONGHOLD_SRC%\Piece.cpp" ^
        "%SITE_STRONGHOLD_SRC%\PiecePlaceCount.cpp" ^
        "%SITE_STRONGHOLD_SRC%\PieceWeight.cpp" ^
        "%SITE_STRONGHOLD_SRC%\StrongholdGenerator.cpp" ^
        "%SITE_STRONGHOLD_SRC%\XrsrRandom.cpp" ^
        -lm -o portal_scan_site.exe
    exit /b !errorlevel!
)

echo No usable C compiler found. Install MSVC Build Tools with a Windows SDK, GCC, or Clang.
exit /b 1
