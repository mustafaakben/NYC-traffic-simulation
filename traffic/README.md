# The four-block green wave

A simulated signal experiment on a stylized stretch of Sixth Avenue from W35 to W39. The only treatment is when four downstream signal cycles start. The camera follows actual vehicle IDs from the model. The demand, signal plans and driver behavior are synthetic. This experiment makes no estimate of current Manhattan travel times or the effects of a real retiming.

## Main result

In 100 paired test runs, moving the start of each downstream green eight seconds later than the preceding one reduced mean W35–W39 time from **61.92 to 31.63 seconds** across the same 40,045 simulated northbound trips. That is 30.29 seconds or 48.9% less time **between the intersection centers**. It excludes the wait to enter at W35. Including the 280 m approach and that wait, scheduled arrival through W39 fell from 103.64 to 73.36 seconds, a 29.2% reduction.

The common start gives vehicles released from W35 little green left at W39. At about 10 m/s each 79 m block takes about eight seconds. Delaying successive greens by about that interval lets the moving queue reach the next light while it is green. Drivers can still wait at W35.

| Signal start pattern | W35–W39 mean, s | Mean stops on those four blocks | Mean from scheduled arrival through W39, s | Mean cross-street time over 280 m, s |
|---|---:|---:|---:|---:|
| All together | 61.92 | 0.87055 | 103.64 | 47.99 |
| 8 s per block | 31.63 | 0.00042 | 73.36 | 47.91 |
| 9 s per block | 34.57 | 0 | 76.42 | 47.94 |
| 10 s per block | 38.47 | 0 | 80.62 | 47.92 |
| Independent offsets, overload stress test | 130.12 | 2.85913 | 619.04 | 47.95 |

- Each row uses 40,045 northbound trips and 38,166 cross-street trips. The table pools trips. Compared with simultaneous starts, mean northbound time improved by 29.43–31.13 seconds in every paired run. Cross-street means ranged from 1.54 seconds faster to 1.29 seconds slower, with 51 of 100 runs faster. Individual vehicles can lose time.
- The choice of comparison matters. The eight-second plan was only 8.5% faster between centers than an already coordinated nine-second progression. The nine- and ten-second plans had no qualifying stops, while the eight-second plan had 17. The search minimized total travel time.
- In the stress test each downstream offset independently takes a random tenth of a second in [0,70) once per seed, with W35 fixed. These poorly coordinated signals often cannot serve the assumed demand. In 97 of 100 runs a source queue formed, with mean northbound admission delay of 244.59 seconds across all trips. Holding unadmitted vehicles in order and draining the finite demand makes that delay visible. This unstable case is unsuitable as a normal baseline.

## Model and comparison

- Project-provided street center distances along the avenue are 0, 79.377, 157.879, 236.326 and 315.153 m. Four northbound lanes cross five one-way streets with two through lanes each. W35, W37 and W39 head west, W36 and W38 east. No one turns or changes lanes. Source centers are 280 m south of W35 and 195 m upstream on cross streets.
- Every 70-second cycle includes 34 s of avenue green, 3 s amber, 3 s all red, 24 s of cross green, 3 s amber and 3 s all red. Offsets shift that entire cycle at a given intersection. Avenue starts at W35 through W39 are [0,0,0,0,0] or [0,8,16,24,32] seconds relative to W35. Cross streets retain all their green time.
- Each lane has an independent pseudorandom stream. Scheduled headways in seconds are 2.65 + (mean − 2.65) × (U₁ + U₂) with independent uniform draws on [0,1). Means are 4.2 s per northbound lane and 11 s per cross lane. Each seed fixes every scheduled arrival, vehicle, driver and lane before signal timing is applied. The fleet mix is 24% cabs, 34% sedans, 29% SUVs, 10% vans and 3% trucks. Desired speeds vary by driver, approximately 10–11.15 m/s northbound and 8.8–9.95 m/s across, with trucks 0.65 m/s slower.
- At 0.1 s intervals drivers accelerate toward desired speed, follow using a time gap and a stopping-distance constraint, and brake for signals. At amber onset drivers too close to stop can proceed. A packed queue calculation reserves room downstream, keeping 16.5 m beyond each street center clear of the projected queue. The simulation checks that stopped vehicles clear the crosswalks. Vehicles that cannot enter at their scheduled time wait outside the modeled lane.
- Five cycles precede the measurement cohort. All vehicles scheduled in the following six cycles [350,770) s enter the analysis, including late exits. Arrivals continue for 180 s after the cohort window and the simulation runs through 2070 s to clear queues. For each seed, timing plans use the same cohort. No measured trip was lost.
- Tuning used seeds 1–12. The candidates were simultaneous starts and uniform steps from 5 to 11 seconds in 0.5 s increments. The winner minimized pooled scheduled-arrival-to-exit seconds per vehicle across both directions. The eight-second result narrowly beat 7.5 s, 63.738 vs 63.836 s. The validation rows use seeds 101–200, separate from tuning. Random offsets use a separate Python generator seeded 20261212. The film uses seed 313.
- An exploratory test with uncoordinated offsets exposed slow vehicles lingering in intersections and insufficient time to drain queues. The model now reserves more downstream room, holds near-stopped late launches and allows more drain time for every plan. Those changes preserved both film traces and the reported primary comparison. The independent-offset runs are a diagnostic of overload and informed these model checks.
- Across the reported runs, there were zero red entries, overlapping opposing flows in the conflict area, stopped vehicles blocking the box or crosswalks, same-lane overlaps or braking steps over 4.5 m/s². Peak braking was 2.642 m/s² or less for the two primary validation plans and 4.484 m/s² for the random stress test. No source admissions were deferred for either primary plan. These are internal consistency checks.
- Straight-through flows, fixed demand, similar driver speeds, perfect signal clocks, simple source queues and open exits favor progression. There are no pedestrians, cycling conflicts, buses dwelling, curb activity, parking maneuvers, turning traffic, network diversions or downstream bottlenecks beyond W39. The simultaneous plan is a teaching comparison. None of these plans represents measured NYC signal settings. Repetition across seeds tests model randomness only.

## Film guide

Both files cover 210 seconds at 10 Hz, beginning 340 seconds into the run. The first W35 green shown starts at t = 10.0 s. There are already queues from previous cycles at the beginning. The camera sees two separate runs from identical demand histories, each using its own plan throughout.

| Cab ID | W35 in both, s | W39 together, s | W39 retimed, s | Trip together, s | Trip retimed, s |
|---|---:|---:|---:|---:|---:|
| 200081 | 33.827 | 102.671 | 66.500 | 68.845 | 32.673 |
| 200073 | 18.701 | 84.889 | 49.818 | 66.188 | 31.116 |
| 74 | 18.574 | 84.976 | 50.552 | 66.403 | 31.978 |
| 300073 | 18.546 | 85.277 | 50.112 | 66.732 | 31.567 |

Cab 200081 waits before W37 from approximately t = 51 to 81 s in the simultaneous run and has no qualifying stop in the retimed segment. At t = 60 s, 57 northbound vehicles between the W35 and W39 centers are below 0.5 m/s in that run versus zero in the retimed run. This is a single frame. The film seed's separate six-cycle measurement cohort averaged 60.87 vs 31.44 s northbound and 46.89 vs 47.88 s across. Highlighted cabs came from the earlier arrivals and are illustrative.

## Interactive comparison

Open [the browser viewer](../docs/index.html) locally. It starts paused 26.2 seconds into the trip. Press play to continue, or restart to watch the two trips from W35. Change the time between greens on the right in half-second increments from 0 to 11 seconds. The left side always stays at 0.

The viewer runs [a JavaScript version](../docs/traffic.js) of the same 14-lane model in the browser using seed 313. Each side starts its clock when that cab crosses W35 and freezes at W39. With the default timings both entries occur at the same instant. Larger offsets can change when the cab first enters. The highlighted symbol is enlarged so you can follow it on a phone. The map is a straight-down rendering of the film's city. The controls and traffic remain interactive offline.

The two trip times refer only to that cab. Several offsets let this particular driver through without stopping. To compare the whole cohort, run `python3 run.py --gap 8` from the repository root. The full study considered 14 candidates. The viewer offers nine extra gaps below 5 seconds for exploration.

To share an example, add `?gap=4.5&t=32.7` to the viewer URL. The first number is the offset in seconds between adjacent lights. The second is the elapsed time in seconds since each cab crossed W35.

### Check the browser against C++

With Node.js 18 or newer, run `node tests/replay.js` from the repository root to check the two published replays. Use `python3 tests/compare.py` to compile the C++ model and compare all 23 slider settings. Each check covers the 731 sampled instants from simulation time 373 to 446 seconds. It compares the vehicle IDs, geometry, position, speed, braking and both signal directions against the C++ data stored to three decimal places.

## Files and variables

- `model.cpp` defines the motion model, signal logic, seeded demand, audits and exports. `study.py` runs the comparison, checks replay clocks, vehicle movement, identities and matched demand, and verifies saved data byte by byte.
- `baseline.json` and `retimed.json` contain `dt`, street positions, 2,101 frames and a `vehicles` dictionary keyed by ID with [lane, type, length, width, hex color]. Each frame contains `lights` and `cross` in street order, G green, Y amber, R red, plus `cars` rows [id, x, y, speed, brake]. Positions are centers in meters, x east and y north, relative to W35 at the avenue center. Speed is m/s. Brake lights turn on below 0.25 m/s or when deceleration exceeds 0.45 m/s². Lanes 0–3 run west to east in the avenue cross-section. Lanes 4–13 are successive south and north pairs for W35 through W39. The export clips offscreen vehicles beyond y = −145 to 460 m or |x| = 178 m on cross streets.
- `baseline.csv` and `retimed.csv` contain all completed seed-313 trips, including those outside the replay. `cabs.csv` selects seven illustrative paired vehicles. Times in seconds are relative to frame zero. `scheduled` is the requested source time. `cohort` marks membership in the analysis window. `entry` and `exit` are interpolated center crossings at W35 and W39 or from 140 m before to 140 m beyond the avenue on cross streets. `seconds` is their difference before rounding. A stop requires ten consecutive samples below 0.5 m/s and resets once speed reaches 2 m/s. `below_half_mps_s` includes even shorter pauses within the route.
- `runs.csv` gives one row per stage, plan and seed with offsets in seconds. `summary.csv` pools each stage and plan. The nb and cross columns report counts, per-trip means, stop-free fractions, times from scheduled arrival to measured exit and mean source admission waits. `all_scheduled_to_exit_s` pools both directions. Audit columns cover the entire run. They count red crossings, intersection ticks with both flows occupying the paved conflict area, vehicle ticks below 0.5 m/s in boxes or crosswalks, overlapping pairs of same-lane vehicles per tick, source-lane ticks with deferred admission, unfinished cohort members and braking ticks above 4.5 m/s². Minimum bumper gap is in meters and peak deceleration in m/s². Zeros denote observed zeros. No missing-value codes are used.

## Reproduction

From this directory run `python3 study.py` to rebuild in a temporary subdirectory and verify the seven saved JSON and CSV files. For a source-only package run `python3 study.py --create` to create missing outputs. Existing files are preserved. Requires Python 3 and a C++17 compiler, with no third-party Python packages. Set `CXX` to choose a compiler. The recorded build used Python 3.9.6 and Apple Clang 21.0.0. Exact floating-point reproduction can depend on platform and compiler.
