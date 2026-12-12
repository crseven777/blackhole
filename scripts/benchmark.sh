#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
bash scripts/run.sh --benchmark
.venv/bin/python simulation/performance.py
