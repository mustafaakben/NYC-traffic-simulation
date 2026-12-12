# Four blocks of Sixth Avenue

**[Try the simulation](https://mustafaakben.github.io/NYC-traffic-simulation/)** · [Watch the 24-second film](https://mustafaakben.github.io/NYC-traffic-simulation/?film=1) · [Download the MP4](https://mustafaakben.github.io/NYC-traffic-simulation/120-mornings.mp4) · [Read the methods](traffic/README.md)

A green light at 39th Street is of very little use if you’re still at 35th.

I sent the same yellow cab up four blocks of Manhattan twice. In one simulation, all five lights turn green at once. In the other, each light turns green eight seconds after the one before it. Same drivers. Same 34 seconds of green at every light. Watch the cab at 37th.

[![The yellow cab in traffic, the two runs side by side and the estimated total travel time over 120 mornings](docs/preview.jpg)](https://mustafaakben.github.io/NYC-traffic-simulation/?film=1)

**Try it yourself.** [Open the two maps](https://mustafaakben.github.io/NYC-traffic-simulation/) and press play. Set the gap to zero and both cabs will move together. Then compare [4.5 seconds](https://mustafaakben.github.io/NYC-traffic-simulation/?gap=4.5&t=32.7) with [5 seconds](https://mustafaakben.github.io/NYC-traffic-simulation/?gap=5&t=32.7). That half-second change per block determines whether this cab has to stop at 39th. You can also [download the project](https://github.com/mustafaakben/NYC-traffic-simulation/archive/refs/heads/main.zip), unzip it and open `docs/index.html` offline.

## What changed?

The cab in the film took **68.8 seconds** on its first trip and **32.7 seconds** on its second. That’s one cab. To see whether the result held up, I compared the plans across 100 pairs of simulations with the same arrivals in each pair.

| What we measured | All at once | 8 seconds apart |
| --- | ---: | ---: |
| Mean time from 35th to 39th, 40,045 northbound trips | 61.92 s | 31.63 s |
| Mean time including the approach and wait to enter | 103.64 s | 73.36 s |
| Mean time on the cross streets, 38,166 trips | 47.99 s | 47.91 s |
| Estimated total on these four blocks over 120 mornings | **2 h 04 min** | **1 h 03 min** |

**Where does the hour come from?** Imagine driving those four blocks once each morning for 120 days. Multiply the unrounded mean time by 120 and round the total to the nearest minute. The difference comes to about an hour for one commuter.

The block lengths come from [NYC Open Data](https://data.cityofnewyork.us/City-Government/Centerline/inkn-q76z). The cars, drivers and signal schedules are simulated. Nobody turns, changes lanes or double-parks. The comparison tells us what happened in this model. It cannot predict the effect of changing real Manhattan signals.

## Run the experiment

You’ll need Python 3.9 or newer and a C++17 compiler such as Clang or GCC. The model uses the Python standard library. On Windows, use WSL with Python and g++.

```sh
git clone https://github.com/mustafaakben/NYC-traffic-simulation.git
cd NYC-traffic-simulation
python3 run.py
```

Try a nine-second gap and count a year of 240 morning trips.

```sh
python3 run.py --gap 9 --mornings 240
```

For a quick comparison, use `python3 run.py --runs 1 --seed 313`. This reports the full measurement cohort for the film’s traffic pattern. The highlighted cab is an earlier arrival. Its individual trip is in [cabs.csv](traffic/cabs.csv).

## Why eight seconds?

Each block is about 79 meters long. A driver moving at 10 meters per second takes about eight seconds to reach the next light. Timing successive greens to that pace is known as a *green wave*.

GPT-6.3 Astra in Codex helped build the model and test 14 timing plans. The search counted travel time on the avenue **and** the cross streets. It chose eight seconds on a separate set of 12 traffic patterns before the 100 paired tests. The starting point matters. Against a nine-second gap, the eight-second plan saved about three seconds per northbound trip.

## Explore the work

| File | What’s inside |
| --- | --- |
| [Interactive viewer](docs/) | A standalone browser simulation, two maps and the film, with no build step |
| [Traffic model](traffic/model.cpp) | Vehicle arrivals, following distances, braking, traffic lights and checks for conflicts |
| [Study and results](traffic/README.md) | How the plans were compared, assumptions, data dictionary and replay format |
| [Summary](traffic/summary.csv) · [All 670 runs](traffic/runs.csv) | Tuning, validation, stress tests and the two runs in the film |
| [Street data](data/README.md) | Four public street segments and their conversion to meters |
| [Film production](RENDERING.md) · [All four cuts](https://github.com/mustafaakben/NYC-traffic-simulation/releases) | The 3D city, camera, animation, original score and rendering instructions |

To check the saved results, run `python3 src/verify.py --data-only`. To rebuild all 670 simulations and compare the seven exported files, run `python3 traffic/study.py`. Both checks leave the published data intact.

Made by [Mustafa Akben](https://x.com/DoktorMoose) with GPT-6.3 Astra and Codex.
