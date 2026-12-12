# Making the film

The [24-second film](docs/120-mornings.mp4) follows taxi 200081. Both halves of the chase use the same camera and the same instant in two simulated runs. The chase runs at three times normal speed. Its clock stops when the first cab reaches 39th. The ending uses the averages from the 100 pairs of validation runs.

## Render the main cut

The production renderer needs a Metal-capable Mac, Xcode Command Line Tools, Bash, FFmpeg with libx264, ffprobe and Python with the two packages in [requirements.txt](requirements.txt). The model and data checks run separately from this toolchain.

Run the following from the repository root. The reference render used Apple silicon, Python 3.13 for the score and FFmpeg 9.0.2. Core Text requests Helvetica Neue Bold and Medium, Barlow Bold and Barlow SemiBold. Font substitutions, GPU and codec versions can change the pixels and encoded bytes.

```sh
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install -r requirements.txt
python3 src/music.py --feature
bash src/feature.sh
python3 src/verify.py --rendered
```

This writes `output/120-mornings.mp4` and stills in `output/stills/`. Scratch files go in `temp/`. The packaged film stays intact. Use `python3 src/verify.py` to check it, including the audio level, duration and every decoded frame.

## Other edits

After generating the main score, `MORNINGS=0 bash src/feature.sh` produces `output/manhattan.mp4` with the original per-trip ending. To generate the 30-second story and the 12-second chase, run these commands in order.

```sh
python3 src/music.py
bash src/film.sh
bash src/encode.sh
bash src/short.sh
python3 src/verify.py --rendered
```

Each film is 1080 × 1350 at 30 frames per second with stereo AAC. The [score](src/music.py) synthesizes the music and street sounds from a fixed seed.

To recreate the overhead map, run `bash src/map.sh`. It renders the streets and buildings to `output/blocks.jpg` with the same camera projection used by [the interactive viewer](docs/view.js). The viewer draws vehicles, lights and cab markers on top.

## Inside the renderer

1. [pack.py](src/pack.py) reads both JSON replays, preserves vehicle IDs and packs their positions at 10 Hz.
2. [render.mm](src/render.mm) builds a headless Metal pipeline. [city.metal](src/city.metal) supplies lighting, materials, shadows and focus.
3. [blocks.h](src/blocks.h), [streets.h](src/streets.h) and [fleet.h](src/fleet.h) build the city and vehicles from geometry. [actors.h](src/actors.h) interpolates the simulated positions. The pedestrians are scenery.
4. [movie.h](src/movie.h) controls the camera, edits and comparison. [signs.h](src/signs.h) draws labels and markers. FFmpeg encodes the frame stream and adds the score.

The two [replay files](traffic/README.md#film-guide) start 340 seconds into the simulation. The cab enters at replay time 33.827 seconds. The original edit’s 62 and 32 seconds are rounded means over 40,045 trips. The new edit multiplies the unrounded means by 120 before rounding to minutes.
