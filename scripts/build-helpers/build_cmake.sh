#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
cd "$PROJECT_ROOT"

BUILD_TYPE="Release"
CMAKE_OPTS=()
BUILD_DIR="build/cmake"
for arg in "$@"; do
  case "$arg" in
    help|--help|-h)
      echo "OpenPID - CMake build wrapper"
      echo "Usage: scripts/build-helpers/build_cmake.sh [build-dir] [Debug|Release] [-DVAR=VALUE ...]"
      exit 0
      ;;
    Debug|Release|RelWithDebInfo) BUILD_TYPE="$arg" ;;
    -D*) CMAKE_OPTS+=("$arg") ;;
    *) BUILD_DIR="$arg" ;;
  esac
done

if command -v python3 >/dev/null 2>&1; then
  python3 scripts/gen_version_header.py >/dev/null || true
elif command -v python >/dev/null 2>&1; then
  python scripts/gen_version_header.py >/dev/null || true
fi

GEN_ARGS=()
if command -v ninja >/dev/null 2>&1; then GEN_ARGS=(-G Ninja); fi
cmake -B "$BUILD_DIR" "${GEN_ARGS[@]}" -DCMAKE_BUILD_TYPE="$BUILD_TYPE" "${CMAKE_OPTS[@]}"
cmake --build "$BUILD_DIR" --config "$BUILD_TYPE"
