param(
    [Parameter(ValueFromRemainingArguments)]
    [string[]]$BuildArgs
)

$ErrorActionPreference = "Stop"
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$ProjectRoot = Resolve-Path "$ScriptDir\..\.."
Push-Location $ProjectRoot

try {
    if ($BuildArgs -contains "help" -or $BuildArgs -contains "--help" -or $BuildArgs -contains "-h") {
        Write-Host ""
        Write-Host "  OpenPID - Meson build wrapper"
    Write-Host "  Usage: scripts\build-helpers\build_meson.ps1 [build-dir] [-Dbuild_tests=true|false] [-Dbuild_examples=true|false]"
        Write-Host ""
        exit 0
    }

    $buildDir = "build\meson\windows"
    $mesonOpts = @()
    foreach ($arg in $BuildArgs) {
        if ($arg -match "^-D") {
            $mesonOpts += $arg
        } elseif ($arg.Trim() -ne "") {
            $buildDir = $arg
        }
    }

    $python = Get-Command "python" -ErrorAction SilentlyContinue
    if ($python) {
        & python "scripts\gen_version_header.py" | Out-Null
    }

    if (Test-Path (Join-Path $buildDir "meson-info")) {
        & meson setup $buildDir --wipe --prefix /windows --bindir binaries --libdir libs @mesonOpts
    } else {
        if (Test-Path $buildDir) { Remove-Item -Recurse -Force $buildDir }
        & meson setup $buildDir --prefix /windows --bindir binaries --libdir libs @mesonOpts
    }
    if ($LASTEXITCODE -ne 0) { exit 1 }

    & meson compile -C $buildDir
    $exitCode = $LASTEXITCODE

    $testSrc = Join-Path $buildDir 'test_pid.exe'
    if (-not (Test-Path $testSrc)) { $testSrc = Join-Path $buildDir 'test_pid' }
    $testDir = Join-Path $buildDir 'tests'
    if (Test-Path $testSrc) {
        New-Item -ItemType Directory -Path $testDir -Force | Out-Null
        Copy-Item $testSrc (Join-Path $testDir ([System.IO.Path]::GetFileName($testSrc))) -Force
    }

    Pop-Location
    exit $exitCode
} catch {
    Pop-Location
    Write-Host "[build_meson] ERROR: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
