@echo off
setlocal enabledelayedexpansion
set "SCRIPT_DIR=%~dp0"
pushd "%SCRIPT_DIR%..\.." >nul

if /i "%~1"=="help" goto :show_help
if /i "%~1"=="--help" goto :show_help
if /i "%~1"=="-h" goto :show_help

where cl.exe >nul 2>&1
if !ERRORLEVEL! NEQ 0 call :try_vcvars
where cl.exe >nul 2>&1
if !ERRORLEVEL! NEQ 0 (
    echo ERROR: cl.exe not found. Use a Visual Studio Developer Prompt or install MSVC.
    popd >nul
    exit /b 1
)
where nmake.exe >nul 2>&1
if !ERRORLEVEL! NEQ 0 (
    echo ERROR: nmake.exe not found. Use a Visual Studio Developer Prompt or install MSVC.
    popd >nul
    exit /b 1
)

python scripts\gen_version_header.py >nul 2>&1
nmake /nologo /f Makefile.nmake %*
set "RC=!ERRORLEVEL!"
popd >nul
exit /b !RC!

:try_vcvars
for %%E in (2022 2019) do for %%D in (Enterprise Professional Community BuildTools) do (
    set "CANDIDATE=%ProgramFiles%\Microsoft Visual Studio\%%E\%%D\VC\Auxiliary\Build\vcvars64.bat"
    if exist "!CANDIDATE!" call "!CANDIDATE!" >nul 2>&1 & goto :eof
    set "CANDIDATE=%ProgramFiles(x86)%\Microsoft Visual Studio\%%E\%%D\VC\Auxiliary\Build\vcvars64.bat"
    if exist "!CANDIDATE!" call "!CANDIDATE!" >nul 2>&1 & goto :eof
)
goto :eof

:show_help
echo.
echo  OpenPID - MSVC / NMake build
echo  ============================
echo.
echo  Usage: scripts\build-helpers\build_msvc.bat [target]
echo.
echo  Targets: all, lib, shared, tests, run-tests, examples, clean, clean-all
echo  Direct:  nmake /f Makefile.nmake [target]
echo.
popd >nul
exit /b 0
