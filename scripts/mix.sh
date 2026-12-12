#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
.venv/bin/python simulation/score.py
ffmpeg -v error -y -i .deps/picture.mp4 -i .deps/score.wav -map 0:v -map 1:a -c:v copy -c:a aac -b:a 256k -movflags +faststart outputs/Event-Horizon.mp4
ffmpeg -v error -y -ss 11 -i outputs/Event-Horizon.mp4 -frames:v 1 outputs/screenshots/film.png
bash scripts/hd.sh
