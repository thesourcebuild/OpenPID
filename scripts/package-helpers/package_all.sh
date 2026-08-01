#!/usr/bin/env bash
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
"$SCRIPT_DIR/package_src.sh"
"$SCRIPT_DIR/package_cmake.sh"
"$SCRIPT_DIR/package_meson.sh"
"$SCRIPT_DIR/package_meson_wrap.sh"
"$SCRIPT_DIR/package_arduino.sh"
echo "All OpenPID packages generated under install/."
