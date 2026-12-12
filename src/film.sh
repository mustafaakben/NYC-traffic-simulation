#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p temp
python3 src/pack.py
sh src/compile.sh
export AA=2
export SHMAP=6144
export FPS=30
temp/drone render | ffmpeg -nostdin -hide_banner -loglevel error -y -f rawvideo -pixel_format rgba -video_size 1080x1350 -framerate 30 -i - \
 -vf "scale=out_color_matrix=bt709:in_range=pc:out_range=tv:flags=accurate_rnd+full_chroma_int,format=yuv420p" -an -c:v libx264 -crf 17 -maxrate 13M -bufsize 18M -preset slow -threads 8 -pix_fmt yuv420p -color_primaries bt709 -colorspace bt709 -color_trc bt709 -g 60 -movflags +faststart temp/drone.mp4
