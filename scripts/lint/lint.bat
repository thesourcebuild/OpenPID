@echo off
setlocal enabledelayedexpansion
set "SCRIPT_DIR=%~dp0"
pushd "%SCRIPT_DIR%..\.." >nul

set "MODE=all"
if /i "%~1"=="format" set "MODE=format"
if /i "%~1"=="check" set "MODE=check"
if /i "%~1"=="fix" set "MODE=fix"
if /i "%~1"=="help" goto :show_help

if not defined CLANG_FORMAT_EXE call :resolve_tool clang-format CLANG_FORMAT_EXE
if not defined CLANG_TIDY_EXE call :resolve_tool clang-tidy CLANG_TIDY_EXE

if not defined CLANG_FORMAT_EXE (
    echo [ERROR] clang-format not found. Set CLANG_FORMAT_EXE to override.
    set "FAIL=1"
)
if not defined CLANG_TIDY_EXE (
    echo [ERROR] clang-tidy not found. Set CLANG_TIDY_EXE to override.
    set "FAIL=1"
)
if "!FAIL!"=="1" exit /b 1

if "!MODE!"=="all" goto :do_format
if "!MODE!"=="format" goto :do_format
goto :do_check

:do_format
echo [lint] Formatting OpenPID C sources...
powershell -NoProfile -ExecutionPolicy Bypass -Command ^
  "Get-ChildItem -Path src,tests,examples-gnuplot -Include *.c,*.h -Recurse | ForEach-Object { & '%CLANG_FORMAT_EXE%' -i $_.FullName }"
if "!MODE!"=="format" exit /b 0

:do_check
if "!MODE!"=="fix" (
    set "EXTRA_FLAGS=-fix-errors"
) else (
    set "EXTRA_FLAGS="
)
echo [lint] Running clang-tidy...
powershell -NoProfile -ExecutionPolicy Bypass -Command ^
  "Get-ChildItem -Path src,tests,examples-gnuplot -Filter *.c -Recurse | ForEach-Object { Write-Host ('Checking: ' + $_.FullName); & '%CLANG_TIDY_EXE%' $_.FullName %EXTRA_FLAGS% -- -std=c99 -Isrc }"
exit /b 0

:resolve_tool
set "%~2="
for /f "delims=" %%P in ('where %~1 2^>nul') do (
    set "%~2=%%P"
    goto :eof
)
for %%D in (
    "%ProgramFiles%\Microsoft Visual Studio\2022\Enterprise\VC\Tools\Llvm\x64\bin"
    "%ProgramFiles%\Microsoft Visual Studio\2022\Professional\VC\Tools\Llvm\x64\bin"
    "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Tools\Llvm\x64\bin"
    "%ProgramFiles%\Microsoft Visual Studio\2022\BuildTools\VC\Tools\Llvm\x64\bin"
) do (
    if exist "%%~D\%~1.exe" (
        set "%~2=%%~D\%~1.exe"
        goto :eof
    )
)
goto :eof

:show_help
echo.
echo  Usage: scripts\lint\lint.bat [format^|check^|fix^|help]
echo.
popd >nul
exit /b 0
