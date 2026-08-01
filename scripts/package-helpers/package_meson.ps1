$ErrorActionPreference = "Stop"
$ProjectRoot = Resolve-Path "$PSScriptRoot\..\.."
Push-Location $ProjectRoot

try {
    $Version = (Get-Content version -TotalCount 1).Trim()
    $PackageName = "OpenPID-$Version-meson"
    $InstallDir = "install\$PackageName"
    if (Test-Path $InstallDir) {
        Get-ChildItem -LiteralPath $InstallDir -Force | Remove-Item -Recurse -Force
    }

    New-Item -ItemType Directory -Path "$InstallDir\include\OpenPID" -Force | Out-Null
    New-Item -ItemType Directory -Path "$InstallDir\src" -Force | Out-Null
    Copy-Item src\open_pid.h, src\open_pid_version.h "$InstallDir\include\OpenPID\" -Force
    Copy-Item src\open_pid.c "$InstallDir\src\" -Force
    foreach ($path in @("examples-embedded", "examples-gnuplot", "examples-matlab", "tests")) {
        if (Test-Path $path) { Copy-Item $path $InstallDir -Recurse -Force }
    }

    $mesonContent = @"
project('OpenPID', 'c', version : '$Version', license : 'MIT', default_options : ['warning_level=3', 'c_std=c99', 'default_library=shared'])
cc = meson.get_compiler('c')
math_dep = cc.find_library('m', required : false)
inc = include_directories('include/OpenPID')
openpid_lib = library('OpenPID', 'src/open_pid.c', include_directories : inc, c_args : ['-DOPENPID_SHARED', '-DBUILD_LIB_SHARED'], install : true)
openpid_dep = declare_dependency(include_directories : inc, link_with : openpid_lib, compile_args : ['-DOPENPID_SHARED'], dependencies : math_dep, version : meson.project_version())
meson.override_dependency('OpenPID', openpid_dep)
if get_option('build_tests')
  executable('test_pid', 'tests/test_pid.c', dependencies : [openpid_dep], install : false)
endif
if get_option('build_examples')
  foreach example : ['basic', 'adaptive_tunings', 'light_regulator', 'p_on_measurement', 'rc', 'rc_ladder_2nd_order', 'rlc_2nd_order', 'relay_output']
    executable(example, 'examples-gnuplot/' + example + '.c', dependencies : [openpid_dep], install : false)
  endforeach
endif
"@
    Set-Content -Path "$InstallDir\meson.build" -Value $mesonContent -Encoding ascii
    Set-Content -Path "$InstallDir\meson_options.txt" -Value @"
option('build_tests', type : 'boolean', value : true, description : 'Build OpenPID unit tests')
option('build_examples', type : 'boolean', value : false, description : 'Build OpenPID C examples')
"@ -Encoding ascii

    foreach ($file in @("README.md", "LICENSE", "version")) { Copy-Item $file $InstallDir -Force }
    Get-ChildItem $InstallDir -Recurse -Include *.exe,*.obj,*.o,*.a,*.lib,*.dll,*.so -ErrorAction SilentlyContinue | Remove-Item -Force
    Write-Host "Meson package ready: $InstallDir"
    Pop-Location
    exit 0
} catch {
    Pop-Location
    Write-Host "Error: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
