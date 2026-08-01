param(
    [Parameter(ValueFromRemainingArguments)]
    [string[]]$BuildArgs
)

$ErrorActionPreference = "Stop"
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$ProjectRoot = Resolve-Path "$ScriptDir\..\.."
Push-Location $ProjectRoot

function Show-Help {
    Write-Host ""
    Write-Host "  OpenPID - GCC / GNU Make build"
    Write-Host "  ==============================="
    Write-Host ""
    Write-Host "  Usage: scripts\build-helpers\build_mingw_gcc.ps1 [target ...]"
    Write-Host ""
    Write-Host "  Targets: all, lib, shared, tests, run-tests, examples, clean, clean-all"
    Write-Host "  Output : build\gcc\windows\{binaries,libs,obj}"
    Write-Host ""
}

try {
    if ($BuildArgs -contains "help" -or $BuildArgs -contains "--help" -or $BuildArgs -contains "-h") {
        Show-Help
        exit 0
    }

    $makeCmd = $null
    foreach ($candidate in @("make", "mingw32-make")) {
        if (Get-Command $candidate -ErrorAction SilentlyContinue) {
            $makeCmd = $candidate
            break
        }
    }
    if (-not $makeCmd) {
        throw "GNU Make not found. Install make or mingw32-make and add it to PATH."
    }

    $python = Get-Command "python" -ErrorAction SilentlyContinue
    if ($python) {
        & python "scripts\gen_version_header.py" | Out-Null
    }

    $targets = if ($BuildArgs.Count -gt 0) { @($BuildArgs) } else { @("all") }
    Write-Host "[build_gcc] Toolchain  : GCC"
    Write-Host "[build_gcc] Build tool : $makeCmd"
    Write-Host "[build_gcc] Output dir : build\gcc\windows"
    Write-Host "[build_gcc] Targets    : $($targets -join ' ')"
    $makeArgs = @("CC=gcc", "PLATFORM=windows") + $targets
    & $makeCmd $makeArgs
    $exitCode = $LASTEXITCODE
    Pop-Location
    exit $exitCode
} catch {
    Pop-Location
    Write-Host "[build_gcc] ERROR: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
