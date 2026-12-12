#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export TMPDIR=$PWD/.deps
cmake -S . -B build/CUDA -DCMAKE_BUILD_TYPE=Release -DEVENT_CUDA=ON >&2
cmake --build build/CUDA -j4 >&2
MODE=CUDA EH_CUDA=1 bash scripts/run.sh "$@"
