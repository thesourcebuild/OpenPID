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
    Write-Host "  OpenPID - CMake build wrapper"
    Write-Host "  ==============================="
    Write-Host ""
    Write-Host "  Usage: scripts\build-helpers\build_cmake.ps1 [Debug|Release] [-DVAR=VALUE ...]"
    Write-Host "  Options: OPENPID_BUILD_TESTS=ON|OFF, OPENPID_BUILD_EXAMPLES=ON|OFF"
    Write-Host "  Output : build\cmake\windows\{binaries,libs}"
    Write-Host ""
}

try {
    if ($BuildArgs -contains "help" -or $BuildArgs -contains "--help" -or $BuildArgs -contains "-h") {
        Show-Help
        exit 0
    }

    $buildType = "Release"
    $cmakeOpts = @()
    foreach ($arg in $BuildArgs) {
        if ($arg -in @("Debug", "Release", "RelWithDebInfo")) {
            $buildType = $arg
        } elseif ($arg -match "^OPENPID_BUILD_(TESTS|EXAMPLES)=(ON|OFF)$") {
            $cmakeOpts += "-D$arg"
        } elseif ($arg -match "^-D") {
            $cmakeOpts += $arg
        }
    }

    $python = Get-Command "python" -ErrorAction SilentlyContinue
    if ($python) {
        & python "scripts\gen_version_header.py" | Out-Null
    }

    $buildDir = "build\cmake"
    $genArgs = @()
    if (Get-Command "ninja" -ErrorAction SilentlyContinue) {
        $genArgs = @("-G", "Ninja")
    }

    & cmake -B $buildDir @genArgs "-DCMAKE_BUILD_TYPE=$buildType" @cmakeOpts
    if ($LASTEXITCODE -ne 0) { exit 1 }
    & cmake --build $buildDir --config $buildType
    $exitCode = $LASTEXITCODE
    Pop-Location
    exit $exitCode
} catch {
    Pop-Location
    Write-Host "[build_cmake] ERROR: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
