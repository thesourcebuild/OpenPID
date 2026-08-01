@echo off
setlocal enabledelayedexpansion
set "SCRIPT_DIR=%~dp0"
set "TOOLCHAIN="
set "REST="

:parse_args
if "%~1"=="" goto :done_parse
if /i "%~1"=="help" if "!TOOLCHAIN!"=="" goto :show_help
if /i "%~1"=="--help" if "!TOOLCHAIN!"=="" goto :show_help
if /i "%~1"=="-h" if "!TOOLCHAIN!"=="" goto :show_help
if /i "%~1"=="msvc"  if "!TOOLCHAIN!"=="" ( set "TOOLCHAIN=msvc" & shift & goto :parse_args )
if /i "%~1"=="gcc"   if "!TOOLCHAIN!"=="" ( set "TOOLCHAIN=gcc" & shift & goto :parse_args )
if /i "%~1"=="mingw" if "!TOOLCHAIN!"=="" ( set "TOOLCHAIN=gcc" & shift & goto :parse_args )
if /i "%~1"=="cmake" if "!TOOLCHAIN!"=="" ( set "TOOLCHAIN=cmake" & shift & goto :parse_args )
if /i "%~1"=="meson" if "!TOOLCHAIN!"=="" ( set "TOOLCHAIN=meson" & shift & goto :parse_args )
if /i "%~1"=="all"   if "!TOOLCHAIN!"=="" ( set "TOOLCHAIN=all" & shift & goto :parse_args )
if "!REST!"=="" ( set "REST=%~1" ) else ( set "REST=!REST! %~1" )
shift
goto :parse_args

:done_parse
if "!TOOLCHAIN!"=="" set "TOOLCHAIN=auto"
if /i "!TOOLCHAIN!"=="msvc"  call "%SCRIPT_DIR%build_msvc.bat" !REST! & exit /b !ERRORLEVEL!
if /i "!TOOLCHAIN!"=="gcc"   call "%SCRIPT_DIR%build_mingw_gcc.bat" !REST! & exit /b !ERRORLEVEL!
if /i "!TOOLCHAIN!"=="cmake" call "%SCRIPT_DIR%build_cmake.bat" !REST! & exit /b !ERRORLEVEL!
if /i "!TOOLCHAIN!"=="meson" call "%SCRIPT_DIR%build_meson.bat" !REST! & exit /b !ERRORLEVEL!
if /i "!TOOLCHAIN!"=="all"   call "%SCRIPT_DIR%build_all.bat" !REST! & exit /b !ERRORLEVEL!

where cl.exe >nul 2>&1
if !ERRORLEVEL! == 0 call "%SCRIPT_DIR%build_msvc.bat" !REST! & exit /b !ERRORLEVEL!
where gcc.exe >nul 2>&1
if !ERRORLEVEL! == 0 call "%SCRIPT_DIR%build_mingw_gcc.bat" !REST! & exit /b !ERRORLEVEL!
where cmake.exe >nul 2>&1
if !ERRORLEVEL! == 0 call "%SCRIPT_DIR%build_cmake.bat" !REST! & exit /b !ERRORLEVEL!
where meson.exe >nul 2>&1
if !ERRORLEVEL! == 0 call "%SCRIPT_DIR%build_meson.bat" !REST! & exit /b !ERRORLEVEL!
echo.
echo  ERROR: No supported C build tool found.
exit /b 1

:show_help
echo.
echo  OpenPID - Unified build dispatcher
echo  ==================================
echo.
echo  Usage: scripts\build-helpers\build.bat [msvc^|gcc^|cmake^|meson^|all] [args...]
echo  Auto:  MSVC ^> GCC ^> CMake ^> Meson
echo.
exit /b 0
