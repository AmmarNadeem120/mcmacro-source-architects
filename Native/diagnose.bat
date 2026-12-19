@echo off
setlocal EnableDelayedExpansion

set "BUILD_DIR=build"
set "BUILD_TEMP=%CD%\build\temp"
if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"
if not exist "%BUILD_TEMP%" mkdir "%BUILD_TEMP%"
set "TMP=%BUILD_TEMP%"
set "TEMP=%BUILD_TEMP%"

echo MCMacro build diagnostics
echo.

where cl >nul 2>nul
if errorlevel 1 (
    set VSWHERE=
    set "VSWHERE_X86=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
    set "VSWHERE_X64=%ProgramFiles%\Microsoft Visual Studio\Installer\vswhere.exe"
    if exist "!VSWHERE_X86!" set "VSWHERE=!VSWHERE_X86!"
    if exist "!VSWHERE_X64!" set "VSWHERE=!VSWHERE_X64!"

    if defined VSWHERE (
        for /f "usebackq tokens=*" %%i in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%i"
        if defined VSINSTALL (
            echo Visual Studio: !VSINSTALL!
            call "!VSINSTALL!\VC\Auxiliary\Build\vcvars64.bat" >nul
        )
    )
)

where cl >nul 2>nul
if errorlevel 1 (
    echo cl.exe: missing
    exit /b 1
)

for /f "tokens=*" %%i in ('where cl') do echo cl.exe: %%i

echo.
echo Checking C headers...
(
    echo #include ^<errno.h^>
    echo int check_errno(void^) { return EINVAL; }
) > "%BUILD_TEMP%\check_header.c"

cl /nologo /std:c11 /c "%BUILD_TEMP%\check_header.c" /Fo:"%BUILD_TEMP%\check_header.obj" >"%BUILD_TEMP%\check_header.out" 2>"%BUILD_TEMP%\check_header.err"
if errorlevel 1 (
    type "%BUILD_TEMP%\check_header.out"
    type "%BUILD_TEMP%\check_header.err"
    exit /b 1
)
echo C headers: ok

echo.
echo Checking link libraries...
(
    echo #include ^<stdio.h^>
    echo int main(void^) { puts("ok"^); return 0; }
) > "%BUILD_TEMP%\check_link.c"

cl /nologo /std:c11 "%BUILD_TEMP%\check_link.c" /Fo:"%BUILD_TEMP%\check_link.obj" /Fe:"%BUILD_TEMP%\check_link.exe" >"%BUILD_TEMP%\check_link.out" 2>"%BUILD_TEMP%\check_link.err"
if errorlevel 1 (
    type "%BUILD_TEMP%\check_link.out"
    type "%BUILD_TEMP%\check_link.err"
    exit /b 1
)
echo Link libraries: ok

echo.
echo Build environment: ok
