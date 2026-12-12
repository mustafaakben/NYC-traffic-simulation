#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p output/stills
ffmpeg -y -v error -nostdin -i temp/drone.mp4 -i temp/score.wav -map 0:v:0 -map 1:a:0 -c:v copy -c:a aac -ar 48000 -b:a 192k -af 'volume=1.25dB' -movflags +faststart -metadata title="Can GPT-6.3 fix New York traffic?" -metadata artist="Mustafa Akben" -metadata comment="Controlled simulation of Sixth Avenue, W 35th–W 39th. Signal plans and demands are hypothetical." output/sixth-avenue.mp4
for pair in "cover 0.77" "signal 10.2" "cab 24.98" "result 28.5" "stopped 22.24"; do
 set -- $pair
 ffmpeg -v error -y -ss "$2" -i output/sixth-avenue.mp4 -frames:v 1 -update 1 -vf format=rgb24 "output/stills/sixth-avenue-$1.png"
done
