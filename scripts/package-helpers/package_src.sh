#!/usr/bin/env bash
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
cd "$PROJECT_ROOT"
VERSION="$(tr -d '\r\n' < version)"
PKG="OpenPID-$VERSION-src"
INSTALL_DIR="install/$PKG"
rm -rf "$INSTALL_DIR"
mkdir -p "$INSTALL_DIR"
for path in src examples-embedded examples-gnuplot examples-matlab docs; do
  [ -e "$path" ] && cp -a "$path" "$INSTALL_DIR/"
done
for file in README.md LICENSE version library.properties library.json keywords.txt Makefile Makefile.nmake CMakeLists.txt meson.build meson_options.txt make nmake; do
  [ -e "$file" ] && cp "$file" "$INSTALL_DIR/"
done
find "$INSTALL_DIR" -type f \( -name "*.exe" -o -name "*.obj" -o -name "*.o" -o -name "*.a" -o -name "*.lib" -o -name "*.dll" -o -name "*.so" \) -delete
echo "Source package ready: $INSTALL_DIR"
