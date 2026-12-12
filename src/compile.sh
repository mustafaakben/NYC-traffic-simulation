#!/bin/sh
set -eu
mkdir -p temp
xcrun clang++ -std=c++20 -O3 -fobjc-arc -Wno-c++11-narrowing -Wno-deprecated-declarations -framework Metal -framework Foundation -framework CoreText -framework CoreGraphics -framework AppKit -framework ImageIO -o temp/drone src/render.mm
