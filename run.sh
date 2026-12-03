#!/usr/bin/env bash
# Launch the native CHMax Editor (C++ / Qt Quick QML).
set -euo pipefail
cd "$(dirname "$0")"

if [[ "${1:-}" == "--self-test" ]]; then
  exec ./cpp/build/core_test /home/midoo/CHMax.chl
fi

exec ./cpp/build/chmax-editor-qml "$@"
