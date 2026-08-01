#!/usr/bin/env bash
# package_arduino.sh — Generate the Arduino library package
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
"$SCRIPT_DIR/package_arduino.ps1"
