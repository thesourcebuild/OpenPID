$ErrorActionPreference = "Stop"
$ProjectRoot = Resolve-Path "$PSScriptRoot\..\.."
Push-Location $ProjectRoot

try {
    $Version = (Get-Content version -TotalCount 1).Trim()
    $InstallDir = "install\Arduino\OpenPID"
    if (Test-Path $InstallDir) {
        Get-ChildItem -LiteralPath $InstallDir -Force | Remove-Item -Recurse -Force
    }

    New-Item -ItemType Directory -Path "$InstallDir\src" -Force | Out-Null
    New-Item -ItemType Directory -Path "$InstallDir\examples" -Force | Out-Null

    Copy-Item src\open_pid.h, src\open_pid_version.h, src\open_pid.c "$InstallDir\src\" -Force

    foreach ($ex in @("basic", "adaptive_tunings", "light_regulator",
                      "p_on_measurement", "rc", "rc_ladder_2nd_order", "relay_output", "rlc_2nd_order")) {
        Copy-Item "examples-embedded\Arduino\$ex" "$InstallDir\examples\" -Recurse -Force
    }

    $props = @"
name=OpenPID
version=$Version
author=Muhammad Hassaan Shah
maintainer=Muhammad Hassaan Shah
sentence=Fixed-step PID controller with anti-windup, rate limiting, and derivative filtering
paragraph=OpenPID provides standalone C99 PID control with P-on-Measurement/P-on-Error, back-calculation or clamp anti-windup, output limits, slew-rate limiting, derivative filtering, and bumpless transfer. Works on any Arduino board with AVR, SAM, SAMD, ESP32, RP2040, or STM32 cores.
category=Signal Input/Output
url=https://github.com/muhammad-hassaan-shah/OpenPID
architectures=*
includes=open_pid.h
license=MIT
"@
    Set-Content -Path "$InstallDir\library.properties" -Value $props -Encoding ascii

    $keywords = @"
########################################
# OpenPID Library keywords.txt
# Syntax highlighting for Arduino IDE
########################################

# Datatypes (KEYWORD1)
PID_struct_t	KEYWORD1

# Enums (KEYWORD1)
PID_Mode_Enum_t	KEYWORD1
PID_Direction_Enum_t	KEYWORD1
PID_POn_Enum_t	KEYWORD1

# Defines (LITERAL1)
PID_ANTIWINDUP_CLAMP	LITERAL1
PID_ANTIWINDUP_BACK_CALCULATION	LITERAL1
PID_ANTIWINDUP_METHOD	LITERAL1
PID_MODE_MANUAL	LITERAL1
PID_MODE_AUTOMATIC	LITERAL1
PID_DIRECT	LITERAL1
PID_REVERSE	LITERAL1
PID_P_ON_ERROR	LITERAL1
PID_P_ON_MEASUREMENT	LITERAL1

# Functions (KEYWORD2)
pid_init	KEYWORD2
pid_init_ms	KEYWORD2
pid_update	KEYWORD2
pid_compute	KEYWORD2
pid_set_tunings	KEYWORD2
pid_set_derivative_filter	KEYWORD2
pid_set_sample_time	KEYWORD2
pid_set_sample_time_ms	KEYWORD2
pid_get_sample_time_ms	KEYWORD2
pid_set_output_limits	KEYWORD2
pid_set_rate_limit	KEYWORD2
pid_set_direction	KEYWORD2
pid_set_proportional_mode	KEYWORD2
pid_set_mode	KEYWORD2
pid_set_anti_windup_gain	KEYWORD2
pid_register_tick_source	KEYWORD2
pid_reset	KEYWORD2
pid_get_kp	KEYWORD2
pid_get_ki	KEYWORD2
pid_get_kd	KEYWORD2
pid_get_mode	KEYWORD2
pid_get_direction	KEYWORD2
pid_get_proportional_mode	KEYWORD2
pid_get_output	KEYWORD2
pid_get_integrator	KEYWORD2
pid_get_anti_windup_gain	KEYWORD2
"@
    Set-Content -Path "$InstallDir\keywords.txt" -Value $keywords -Encoding ascii

    foreach ($file in @("LICENSE", "README.md")) {
        if (Test-Path $file) { Copy-Item $file $InstallDir -Force }
    }

    Get-ChildItem $InstallDir -Recurse -Include *.exe,*.obj,*.o,*.a,*.lib,*.dll,*.so -ErrorAction SilentlyContinue | Remove-Item -Force
    Write-Host "Arduino package ready: $InstallDir"
    Pop-Location
    exit 0
} catch {
    Pop-Location
    Write-Host "Error: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
