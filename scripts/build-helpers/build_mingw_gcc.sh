#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
cd "$PROJECT_ROOT"

if [[ " ${*:-} " =~ " help " || " ${*:-} " =~ " --help " || " ${*:-} " =~ " -h " ]]; then
  echo "OpenPID - GCC / GNU Make build"
  echo "Usage: scripts/build-helpers/build_mingw_gcc.sh [all|lib|shared|tests|run-tests|examples|clean|clean-all]"
  exit 0
fi

if command -v python3 >/dev/null 2>&1; then
  python3 scripts/gen_version_header.py >/dev/null || true
elif command -v python >/dev/null 2>&1; then
  python scripts/gen_version_header.py >/dev/null || true
fi

targets=("$@")
if [ ${#targets[@]} -eq 0 ]; then targets=(all); fi
make CC=gcc PLATFORM=linux "${targets[@]}"
