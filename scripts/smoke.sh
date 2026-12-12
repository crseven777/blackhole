#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
bash scripts/run.sh --smoke
bash scripts/run.sh --science
mkdir -p outputs/screenshots
.venv/bin/python -c 'from PIL import Image; Image.open(".deps/probe.ppm").save("outputs/screenshots/desktop.png")'
.venv/bin/python -c 'from PIL import Image; Image.open(".deps/science.ppm").save("outputs/screenshots/science.png")'
