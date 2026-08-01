#!/usr/bin/env bash
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
cd "$PROJECT_ROOT"
VERSION="$(tr -d '\r\n' < version)"
PKG="OpenPID-$VERSION-meson"
INSTALL_DIR="install/$PKG"
rm -rf "$INSTALL_DIR"
mkdir -p "$INSTALL_DIR/include/OpenPID" "$INSTALL_DIR/src"
cp src/open_pid.h src/open_pid_version.h "$INSTALL_DIR/include/OpenPID/"
cp src/open_pid.c "$INSTALL_DIR/src/"
for path in examples-embedded examples-gnuplot examples-matlab; do
  [ -e "$path" ] && cp -a "$path" "$INSTALL_DIR/"
done
cat > "$INSTALL_DIR/meson.build" <<CONFIG
project('OpenPID', 'c', version : '$VERSION', license : 'MIT', default_options : ['warning_level=3', 'c_std=c99', 'default_library=shared'])
cc = meson.get_compiler('c')
math_dep = cc.find_library('m', required : false)
inc = include_directories('include/OpenPID')
openpid_lib = library('OpenPID', 'src/open_pid.c', include_directories : inc, c_args : ['-DOPENPID_SHARED', '-DBUILD_LIB_SHARED'], install : true)
openpid_dep = declare_dependency(include_directories : inc, link_with : openpid_lib, compile_args : ['-DOPENPID_SHARED'], dependencies : math_dep, version : meson.project_version())
meson.override_dependency('OpenPID', openpid_dep)
if get_option('build_examples')
  foreach example : ['basic', 'adaptive_tunings', 'light_regulator', 'p_on_measurement', 'rc', 'rc_ladder_2nd_order', 'rlc_2nd_order', 'relay_output']
    executable(example, 'examples-gnuplot/' + example + '.c', dependencies : [openpid_dep], install : false)
  endforeach
endif
CONFIG
echo "option('build_examples', type : 'boolean', value : false, description : 'Build OpenPID C examples')" > "$INSTALL_DIR/meson_options.txt"
cp README.md LICENSE version "$INSTALL_DIR/"
find "$INSTALL_DIR" -type f \( -name "*.exe" -o -name "*.obj" -o -name "*.o" -o -name "*.a" -o -name "*.lib" -o -name "*.dll" -o -name "*.so" \) -delete
echo "Meson package ready: $INSTALL_DIR"
