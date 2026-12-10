@echo off
setlocal enabledelayedexpansion

set "ROOT=%~dp0"
if "%ROOT:~-1%"=="\" set "ROOT=%ROOT:~0,-1%"

if not exist "%ROOT%\build" mkdir "%ROOT%\build"

if not defined VSCMD_VER (
    set "VCVARS="
    for %%P in (
        "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
        "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
        "C:\Program Files\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
        "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvars64.bat"
    ) do (
        if exist %%P if not defined VCVARS set "VCVARS=%%~P"
    )
    if not defined VCVARS (
        echo [ERROR] No se encontro vcvars64.bat de Visual Studio.
        exit /b 1
    )
    call "!VCVARS!" >nul
    if errorlevel 1 exit /b 1
)

set "PDC_DIR=%ROOT%\third_party\pdcurses"
set "PDC_LIB=%PDC_DIR%\wincon\pdcurses.lib"

if not exist "%PDC_LIB%" (
    echo [BUILD] Compilando PDCursesMod estatico...
    pushd "%PDC_DIR%\wincon"
    nmake -f Makefile.vc WIDE=Y UTF8=Y pdcurses.lib
    if errorlevel 1 (
        popd
        exit /b 1
    )
    popd
)

set "CFLAGS=/nologo /W4 /O2 /std:c11 /utf-8 /D_CRT_SECURE_NO_WARNINGS /DPDC_WIDE /DPDC_FORCE_UTF8 /I"%PDC_DIR%""
set "LIBS="%PDC_LIB%" user32.lib advapi32.lib winmm.lib"

if exist "%ROOT%\src\main.c" (
    echo [BUILD] Compilando ping_pong.exe...
    cl %CFLAGS% /Fe:"%ROOT%\build\ping_pong.exe" /Fo:"%ROOT%\build\\" "%ROOT%\src\main.c" "%ROOT%\src\game.c" "%ROOT%\src\tui.c" /link %LIBS%
    if errorlevel 1 exit /b 1
)

if exist "%ROOT%\tests\test_ping_pong.c" (
    echo [BUILD] Compilando test_ping_pong.exe...
    cl /nologo /W4 /O2 /std:c11 /utf-8 /D_CRT_SECURE_NO_WARNINGS /Fe:"%ROOT%\build\test_ping_pong.exe" /Fo:"%ROOT%\build\\" "%ROOT%\tests\test_ping_pong.c" "%ROOT%\src\game.c"
    if errorlevel 1 exit /b 1
)

echo [BUILD] Compilacion finalizada correctamente.
exit /b 0
