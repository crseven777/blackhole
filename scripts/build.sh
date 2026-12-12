#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mode=${1:-Release}
export TMPDIR=$PWD/.deps
cmake -S . -B "build/$mode" -DCMAKE_BUILD_TYPE="$mode"
cmake --build "build/$mode" -j4
