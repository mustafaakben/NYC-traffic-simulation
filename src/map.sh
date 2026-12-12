#!/bin/bash
# Render an empty, directly overhead view from the same geometry as the film.
# docs/view.js uses the same 42.977 degree vertical field of view and camera height.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p output
python3 src/pack.py
sh src/compile.sh
echo '-1 0 0 177.5765 0 90 560 42.977 0 1.035' |
  AA=2 SHMAP=6144 W=1152 H=1824 temp/drone inspect |
  ffmpeg -nostdin -v error -y -f rawvideo -pixel_format rgba -video_size 1152x1824 \
    -i - -frames:v 1 -q:v 2 -update 1 output/blocks.jpg
