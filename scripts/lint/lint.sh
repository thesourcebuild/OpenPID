#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
cd "$PROJECT_ROOT"

MODE="${1:-all}"
if [ "$MODE" = "help" ] || [ "$MODE" = "--help" ] || [ "$MODE" = "-h" ]; then
  echo "Usage: scripts/lint/lint.sh [format|check|fix|help]"
  exit 0
fi

CLANG_FORMAT_EXE="${CLANG_FORMAT_EXE:-$(command -v clang-format || true)}"
CLANG_TIDY_EXE="${CLANG_TIDY_EXE:-$(command -v clang-tidy || true)}"

if [ -z "$CLANG_FORMAT_EXE" ]; then echo "[ERROR] clang-format not found" >&2; exit 1; fi
if [ -z "$CLANG_TIDY_EXE" ]; then echo "[ERROR] clang-tidy not found" >&2; exit 1; fi

if [ "$MODE" = "all" ] || [ "$MODE" = "format" ]; then
  find src tests examples-gnuplot \( -name "*.c" -o -name "*.h" \) -print0 | xargs -0 "$CLANG_FORMAT_EXE" -i
fi

if [ "$MODE" = "all" ] || [ "$MODE" = "check" ] || [ "$MODE" = "fix" ]; then
  EXTRA_FLAGS=()
  if [ "$MODE" = "fix" ]; then EXTRA_FLAGS=(-fix-errors); fi
  while IFS= read -r -d '' file; do
    echo "Checking: $file"
    "$CLANG_TIDY_EXE" "$file" "${EXTRA_FLAGS[@]}" -- -std=c99 -Isrc
  done < <(find src tests examples-gnuplot -name "*.c" -print0)
fi
