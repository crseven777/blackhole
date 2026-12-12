#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export MPLCONFIGDIR=$PWD/.deps/mpl XDG_CACHE_HOME=$PWD/.deps/cache TMPDIR=$PWD/.deps MPLBACKEND=Agg
exec .venv/bin/python simulation/validate_geodesics.py
