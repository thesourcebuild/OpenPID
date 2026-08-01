$ErrorActionPreference = "Stop"
$ProjectRoot = Resolve-Path "$PSScriptRoot\..\.."
Push-Location $ProjectRoot

try {
    $Version = (Get-Content version -TotalCount 1).Trim()
    $WrapDir = "install\wrap"
    New-Item -ItemType Directory -Path $WrapDir -Force | Out-Null
    $content = @"
[wrap-git]
url = https://github.com/thesourcebuild/OpenPID.git
revision = v$Version

[provide]
OpenPID = openpid_dep
"@
    Set-Content -Path "$WrapDir\OpenPID.wrap" -Value $content -Encoding ascii
    Write-Host "Meson wrap ready: $WrapDir\OpenPID.wrap"
    Pop-Location
    exit 0
} catch {
    Pop-Location
    Write-Host "Error: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
