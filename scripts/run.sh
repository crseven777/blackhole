#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mode=${MODE:-Release}
if [[ ! -x build/$mode/event_horizon ]]; then
    if [[ "$mode" == CUDA ]]; then
        exec bash scripts/cuda.sh "$@" 
    fi
    bash scripts/build.sh "$mode" >&2
fi
if [[ ${PRIME:-1} == 1 && -e /dev/nvidia0 ]]; then
    export __NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia
fi
export __GL_SHADER_DISK_CACHE=0
exec "build/$mode/event_horizon" "$@"
