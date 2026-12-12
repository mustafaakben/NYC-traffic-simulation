#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p output/stills
mkdir -p temp
python3 src/pack.py
sh src/compile.sh
export AA=2
export SHMAP=6144
export FPS=30
QUICK=1 AUDIT=1 temp/drone render 2>temp/marker.log | ffmpeg -nostdin -hide_banner -loglevel error -y -f rawvideo -pixel_format rgba -video_size 1080x1350 -framerate 30 -i - \
 -vf "scale=out_color_matrix=bt709:in_range=pc:out_range=tv:flags=accurate_rnd+full_chroma_int,format=yuv420p" -an -c:v libx264 -crf 17 -maxrate 13M -bufsize 18M -preset slow -threads 8 -pix_fmt yuv420p -color_primaries bt709 -colorspace bt709 -color_trc bt709 -g 60 -movflags +faststart temp/short.mp4

ffmpeg -y -v error -nostdin -i temp/short.mp4 -ss 00:00:18 -i temp/score.wav -map 0:v:0 -map 1:a:0 -c:v copy -c:a aac -b:a 192k -ar 48000 -af 'volume=1.20dB,afade=t=in:d=0.04' -t 12 -movflags +faststart -metadata title="Follow the yellow cab" -metadata artist="Mustafa Akben" -metadata comment="GPT-6.3 signal coordination experiment. Simulated traffic on Sixth Avenue." output/follow-the-cab.mp4
for pair in "near 0.93" "far 10.3" "split 8.45"; do
 set -- $pair
 ffmpeg -v error -y -ss "$2" -i output/follow-the-cab.mp4 -frames:v 1 -update 1 -vf format=rgb24 "output/stills/follow-the-cab-$1.png"
done
