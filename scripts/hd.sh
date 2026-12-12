#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
ffmpeg -v error -y -i outputs/Event-Horizon.mp4 -vf "scale=1920:804:flags=lanczos" -c:v libx264 -crf 18 -threads 10 -preset medium -pix_fmt yuv420p -c:a copy -movflags +faststart outputs/Event-Horizon-HD.mp4
