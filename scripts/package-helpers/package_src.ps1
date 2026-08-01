$ErrorActionPreference = "Stop"
$ProjectRoot = Resolve-Path "$PSScriptRoot\..\.."
Push-Location $ProjectRoot

try {
    $Version = (Get-Content version -TotalCount 1).Trim()
    $PackageName = "OpenPID-$Version-src"
    $InstallDir = "install\$PackageName"
    if (Test-Path $InstallDir) { Remove-Item -Recurse -Force $InstallDir }
    New-Item -ItemType Directory -Path $InstallDir -Force | Out-Null

    foreach ($path in @("src", "examples-embedded", "examples-gnuplot", "examples-matlab", "docs")) {
        if (Test-Path $path) { Copy-Item $path $InstallDir -Recurse -Force }
    }
    foreach ($file in @("README.md", "LICENSE", "version", "library.properties", "library.json", "keywords.txt", "Makefile", "Makefile.nmake", "CMakeLists.txt", "meson.build", "meson_options.txt", "make", "nmake")) {
        if (Test-Path $file) { Copy-Item $file $InstallDir -Force }
    }
    Get-ChildItem $InstallDir -Recurse -Include *.exe,*.obj,*.o,*.a,*.lib,*.dll,*.so -ErrorAction SilentlyContinue | Remove-Item -Force

    Write-Host "Source package ready: $InstallDir"
    Pop-Location
    exit 0
} catch {
    Pop-Location
    Write-Host "Error: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
