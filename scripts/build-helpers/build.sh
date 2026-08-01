#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TOOLCHAIN="auto"
REST=()

show_help() {
  cat <<HELP

OpenPID - Unified build dispatcher
==================================

Usage: scripts/build-helpers/build.sh [gcc|cmake|meson|all] [args...]

HELP
}

for arg in "$@"; do
  if [ "$TOOLCHAIN" = "auto" ]; then
    case "$arg" in
      help|--help|-h) show_help; exit 0 ;;
      gcc|cmake|meson|all) TOOLCHAIN="$arg"; continue ;;
      mingw) TOOLCHAIN="gcc"; continue ;;
    esac
  fi
  REST+=("$arg")
done

run_script() {
  "$SCRIPT_DIR/$1" "${REST[@]}"
}

case "$TOOLCHAIN" in
  gcc) run_script build_mingw_gcc.sh ;;
  cmake) run_script build_cmake.sh ;;
  meson) run_script build_meson.sh ;;
  all)
    command -v make >/dev/null 2>&1 && run_script build_mingw_gcc.sh
    command -v cmake >/dev/null 2>&1 && run_script build_cmake.sh
    command -v meson >/dev/null 2>&1 && run_script build_meson.sh
    ;;
  auto)
    if command -v make >/dev/null 2>&1 && command -v gcc >/dev/null 2>&1; then run_script build_mingw_gcc.sh
    elif command -v cmake >/dev/null 2>&1; then run_script build_cmake.sh
    elif command -v meson >/dev/null 2>&1; then run_script build_meson.sh
    else echo "ERROR: no supported build tool found" >&2; exit 1
    fi
    ;;
esac
