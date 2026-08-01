param(
    [string]$Backend = "gcc",
    [string]$WslDist,
    [Parameter(ValueFromRemainingArguments)]
    [string[]]$BuildArgs
)

$ErrorActionPreference = "Stop"
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$ProjectRoot = Resolve-Path "$ScriptDir\..\.."

if ($Backend -in @("help", "--help", "-h")) {
    Write-Host ""
    Write-Host "  OpenPID - build_wsl wrapper"
    Write-Host "  Usage: scripts\build-helpers\build_wsl.bat [-Backend gcc|cmake|meson|all] [targets...]"
    Write-Host ""
    exit 0
}

if ($Backend -notin @("gcc", "cmake", "meson", "all")) {
    $BuildArgs = @($Backend) + @($BuildArgs)
    $Backend = "gcc"
}

function Normalize-WslName([string]$Name) {
    if ($null -eq $Name) { return $null }
    return (($Name -replace "`0", "").Trim())
}

function Get-DefaultWslDistro {
    $distros = @(wsl.exe --list --quiet 2>$null | ForEach-Object { Normalize-WslName $_ }) | Where-Object { $_ }
    if (-not $distros -or $distros.Count -eq 0) {
        throw "No WSL distributions are installed. Install a distro first (e.g. Ubuntu) or pass -WslDist."
    }

    $preferred = $distros | Where-Object { $_ -notmatch '^docker-desktop' } | Select-Object -First 1
    if ($preferred) { return $preferred }
    return $distros[0]
}

if (-not $WslDist) {
    $WslDist = Get-DefaultWslDistro
}

$WslDist = Normalize-WslName $WslDist

$drive = $ProjectRoot.Drive.Name.ToLower()
$rel = $ProjectRoot.Path.Substring(3) -replace '\\', '/'
$wslPath = "/mnt/$drive/$rel"

function Invoke-WslScript($script) {
    $buildDir = $null
    if ($script -eq "build_cmake.sh") { $buildDir = "build/cmake/linux" }
    elseif ($script -eq "build_meson.sh") { $buildDir = "build/meson/linux" }

    $argString = $BuildArgs -join ' '
    if ($buildDir) {
        $cmd = "bash scripts/build-helpers/$script $buildDir $argString"
    } else {
        $cmd = "bash scripts/build-helpers/$script $argString"
    }
    Write-Host "[build_wsl] $cmd"
    wsl -d $WslDist --cd "$wslPath" -- bash -lc "$cmd"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

switch ($Backend) {
    "gcc" { Invoke-WslScript "build_mingw_gcc.sh" }
    "cmake" { Invoke-WslScript "build_cmake.sh" }
    "meson" { Invoke-WslScript "build_meson.sh" }
    "all" {
        Invoke-WslScript "build_mingw_gcc.sh"
        Invoke-WslScript "build_cmake.sh"
        Invoke-WslScript "build_meson.sh"
    }
}
