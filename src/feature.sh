#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p temp output/stills
export MORNINGS=${MORNINGS:-1}
name=120-mornings
if [ "$MORNINGS" = 0 ]; then name=manhattan; fi
python3 src/pack.py
sh src/compile.sh
export AA=2
export SHMAP=6144
export FPS=30
FEATURE=1 AUDIT=1 temp/drone render 2>temp/feature-marker.log | ffmpeg -nostdin -hide_banner -loglevel error -y -f rawvideo -pixel_format rgba -video_size 1080x1350 -framerate 30 -i - \
 -vf "scale=out_color_matrix=bt709:in_range=pc:out_range=tv:flags=accurate_rnd+full_chroma_int,format=yuv420p" -an -c:v libx264 -crf 17 -maxrate 13M -bufsize 18M -preset slow -threads 8 -pix_fmt yuv420p -color_primaries bt709 -colorspace bt709 -color_trc bt709 -g 60 -movflags +faststart temp/feature.mp4

ffmpeg -y -v error -nostdin -i temp/feature.mp4 -i temp/feature.wav -map 0:v:0 -map 1:a:0 -c:v copy -c:a aac -b:a 192k -ar 48000 -af 'volume=1.20dB' -movflags +faststart -metadata title="Can GPT-6.3 fix New York traffic?" -metadata artist="Mustafa Akben" -metadata comment="Simulation of four blocks of Sixth Avenue. Both signal plans are hypothetical." "output/$name.mp4"
for pair in "queue 0.32" "lights 6.81" "watch 11.8" "cabs 19.15" "mean 22.3"; do
 set -- $pair
 ffmpeg -v error -y -ss "$2" -i "output/$name.mp4" -frames:v 1 -update 1 -vf format=rgb24 "output/stills/$name-$1.png"
done
