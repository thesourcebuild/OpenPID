#!/usr/bin/env bash
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
cd "$PROJECT_ROOT"
VERSION="$(tr -d '\r\n' < version)"
mkdir -p install/wrap
cat > install/wrap/OpenPID.wrap <<CONFIG
[wrap-git]
url = https://github.com/thesourcebuild/OpenPID.git
revision = v$VERSION

[provide]
OpenPID = openpid_dep
CONFIG
echo "Meson wrap ready: install/wrap/OpenPID.wrap"
