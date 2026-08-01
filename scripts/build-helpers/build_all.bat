@echo off
setlocal enabledelayedexpansion
set "SCRIPT_DIR=%~dp0"
pushd "%SCRIPT_DIR%" >nul

call :try_vcvars

where cl.exe >nul 2>&1
if !ERRORLEVEL! == 0 call "build_msvc.bat" %* || exit /b !ERRORLEVEL!
where gcc.exe >nul 2>&1
if !ERRORLEVEL! == 0 call "build_mingw_gcc.bat" %* || exit /b !ERRORLEVEL!
where cmake.exe >nul 2>&1
if !ERRORLEVEL! == 0 call "build_cmake.bat" %* || exit /b !ERRORLEVEL!
where meson.exe >nul 2>&1
if !ERRORLEVEL! == 0 call "build_meson.bat" %* || exit /b !ERRORLEVEL!

popd >nul
exit /b 0

:try_vcvars
where cl.exe >nul 2>&1
if !ERRORLEVEL! == 0 goto :eof
for %%E in (2022 2019) do (
    for %%D in (Enterprise Professional Community BuildTools) do (
        set "CANDIDATE=%ProgramFiles%\Microsoft Visual Studio\%%E\%%D\VC\Auxiliary\Build\vcvars64.bat"
        if exist "!CANDIDATE!" (
            call "!CANDIDATE!" >nul 2>&1
            goto :eof
        )
        set "CANDIDATE=%ProgramFiles(x86)%\Microsoft Visual Studio\%%E\%%D\VC\Auxiliary\Build\vcvars64.bat"
        if exist "!CANDIDATE!" (
            call "!CANDIDATE!" >nul 2>&1
            goto :eof
        )
    )
)
goto :eof
