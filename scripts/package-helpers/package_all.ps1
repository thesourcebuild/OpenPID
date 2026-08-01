$ErrorActionPreference = "Stop"
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path

try {
    Write-Host "== OpenPID packaging: all ==" -ForegroundColor Cyan
    & "$ScriptDir\package_src.ps1"
    if ($LASTEXITCODE -ne 0) { throw "source package failed" }
    & "$ScriptDir\package_cmake.ps1"
    if ($LASTEXITCODE -ne 0) { throw "CMake package failed" }
    & "$ScriptDir\package_meson.ps1"
    if ($LASTEXITCODE -ne 0) { throw "Meson package failed" }
    & "$ScriptDir\package_meson_wrap.ps1"
    if ($LASTEXITCODE -ne 0) { throw "Meson wrap failed" }
    & "$ScriptDir\package_arduino.ps1"
    if ($LASTEXITCODE -ne 0) { throw "Arduino package failed" }
    Write-Host "All OpenPID packages generated under install/." -ForegroundColor Green
    exit 0
} catch {
    Write-Host "ERROR: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
