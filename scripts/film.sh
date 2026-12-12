#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
command -v ffmpeg >/dev/null
mkdir -p outputs .deps
bash scripts/build.sh
bash scripts/run.sh --film | ffmpeg -hide_banner -loglevel error -y \
    -f rawvideo -pixel_format rgba -video_size 3840x1608 -framerate 24 -i pipe:0 \
    -vf "vflip,scale=out_color_matrix=bt709:out_range=tv,format=yuv420p" \
    -colorspace bt709 -color_primaries bt709 -color_trc bt709 \
    -c:v libx264 -threads 12 -preset fast -crf 15 -movflags +faststart .deps/picture.mp4
test "$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 .deps/picture.mp4)" = 432
bash scripts/mix.sh
