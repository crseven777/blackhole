#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export TMPDIR=$PWD/.deps
if [[ $# == 0 ]]; then
    preset=()
    if [[ -f outputs/session.txt ]]; then preset=(--preset outputs/session.txt); fi
    set -- --size 1280x720 --seconds 4 --fps 30 --output outputs/orbit.mp4 --replace "${preset[@]}"
fi
exec .venv/bin/python scripts/export.py "$@"
