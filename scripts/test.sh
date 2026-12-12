#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mode=${1:-Release}
unset EH_CUDA
if [[ ${PRIME:-1} == 1 && -e /dev/nvidia0 ]]; then
    export __NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia
fi
export __GL_SHADER_DISK_CACHE=0
ctest --test-dir "build/$mode" --output-on-failure
