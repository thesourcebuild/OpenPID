#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
cd "$PROJECT_ROOT"

BUILD_DIR="build/meson/linux"
MESON_OPTS=()
for arg in "$@"; do
  case "$arg" in
    help|--help|-h)
      echo "OpenPID - Meson build wrapper"
      echo "Usage: scripts/build-helpers/build_meson.sh [build-dir] [-Dbuild_tests=true|false] [-Dbuild_examples=true|false]"
      exit 0
      ;;
    -D*) MESON_OPTS+=("$arg") ;;
    *) BUILD_DIR="$arg" ;;
  esac
done

if command -v python3 >/dev/null 2>&1; then
  python3 scripts/gen_version_header.py >/dev/null || true
elif command -v python >/dev/null 2>&1; then
  python scripts/gen_version_header.py >/dev/null || true
fi

if [ -d "$BUILD_DIR/meson-info" ] && [ -f "$BUILD_DIR/build.ninja" ]; then
  meson setup "$BUILD_DIR" --wipe --prefix /linux --bindir binaries --libdir libs "${MESON_OPTS[@]}"
else
  rm -rf "$BUILD_DIR"
  meson setup "$BUILD_DIR" --prefix /linux --bindir binaries --libdir libs "${MESON_OPTS[@]}"
fi
meson compile -C "$BUILD_DIR"

mkdir -p "$BUILD_DIR/tests"
if [ -f "$BUILD_DIR/test_pid.exe" ]; then
  cp "$BUILD_DIR/test_pid.exe" "$BUILD_DIR/tests/"
elif [ -f "$BUILD_DIR/test_pid" ]; then
  cp "$BUILD_DIR/test_pid" "$BUILD_DIR/tests/"
fi
