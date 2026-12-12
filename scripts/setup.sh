#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
[[ $(dpkg --print-architecture) == amd64 ]] || { echo '需要 Ubuntu amd64'; exit 1; }
mkdir -p .deps
export TMPDIR=$PWD/.deps XDG_CACHE_HOME=$PWD/.deps/cache
fetch() {
    local url=$1 file=.deps/$2 hash=$3
    if ! echo "$hash  $file" | sha256sum -c --status; then
        curl --fail --location --retry 3 "$url" -o "$file"
    fi
    echo "$hash  $file" | sha256sum -c -
}
unpack() {
    fetch "https://archive.ubuntu.com/ubuntu/pool/$1" "${1##*/}" "$2"
    dpkg-deb -x ".deps/${1##*/}" .deps
}
unpack universe/g/glfw3/libglfw3_3.3.6-1_amd64.deb a7fe08d4ded1c376e8b008fdeef220b8a0335258a05c542982424cdb43b61af3
unpack universe/g/glfw3/libglfw3-dev_3.3.6-1_amd64.deb 2b2a68725a34dd69bcce045282806f1d1ffa6c43376aa1023058683f51a31b02
unpack main/g/glm/libglm-dev_0.9.9.8+ds-2_all.deb e01d71215c18bde79da26c9b37ded4a6bb346bcfea7ff459bf39a6b53f7bb88e
fetch https://codeload.github.com/ocornut/imgui/tar.gz/refs/tags/v1.91.9b imgui.tar.gz 8e1bbc76c71d74fef2fb85db7e7ca8eba13d6a86623c54992b60162db554ffdb
fetch https://raw.githubusercontent.com/nothings/stb/f0569113c93ad095470c54bf34a17b36646bbbb5/stb_image_write.h stb_image_write.h cbd5f0ad7a9cf4468affb36354a1d2338034f2c12473cf1a8e32053cb6914a05
tar xzf .deps/imgui.tar.gz -C .deps
[[ -x .venv/bin/python ]] || python3 -m venv .venv
.venv/bin/python -m pip install --disable-pip-version-check glad2==2.0.8 -r simulation/requirements.txt
.venv/bin/python -m glad --reproducible --api gl:core=4.5 --extensions '' --out-path .deps/glad c
