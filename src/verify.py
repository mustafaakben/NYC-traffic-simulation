"""Check the traffic results, plus the packaged film or locally rendered cuts."""

import argparse
import csv
import hashlib
import json
import re
import subprocess
import sys
from collections import Counter
from pathlib import Path

parser = argparse.ArgumentParser(description=__doc__)
modes = parser.add_mutually_exclusive_group()
modes.add_argument(
    "--data-only", action="store_true", help="Skip the video and audio checks"
)
modes.add_argument(
    "--rendered", action="store_true", help="Check the MP4s in output/ instead"
)
args = parser.parse_args()
if not __debug__:
    raise SystemExit("Run verification without -O or PYTHONOPTIMIZE.")


def table(path):
    with Path(path).open(newline="") as f:
        return list(csv.DictReader(f))


coords = table("data/processed/sixth-avenue.csv")
assert [int(x["street"]) for x in coords] == list(range(35, 40))
source = {
    str(x["physicalid"]): x
    for x in json.loads(Path("data/raw/2026-12-12-sixth-avenue.json").read_bytes())
}
pos = [float(x["y_m"]) for x in coords]
for i, r in enumerate(coords[:-1]):
    assert round(float(source[r["physicalid"]]["segmentlength"]) * 0.3048, 3) == round(
        pos[i + 1] - pos[i], 3
    )
assert pos[-1] == 315.153
print("Four NYC centerline lengths verified, total 315.153 m.")
runs = table("traffic/runs.csv")
assert Counter(r["stage"] for r in runs) == {
    "film": 2,
    "tuning": 168,
    "validation": 500,
}
zero_fields = [
    "red_entries",
    "conflict_ticks",
    "blocked_box_ticks",
    "overlap_ticks",
    "hard_brake_ticks",
    "unfinished",
]
for field in zero_fields:
    assert sum(int(r[field]) for r in runs) == 0
print("670 runs. All internal checks passed for " + ", ".join(zero_fields) + ".")


def mean(rows, key, weight):
    return sum(float(x[key]) * int(x[weight]) for x in rows) / sum(
        int(x[weight]) for x in rows
    )


def indexed(rows):
    return {x["seed"]: x for x in rows}


summary = table("traffic/summary.csv")
best = min(
    (x for x in summary if x["stage"] == "tuning"),
    key=lambda x: float(x["all_scheduled_to_exit_s"]),
)
assert best["plan"] == "step-8"
print("Tuning winner across both directions, 8-second offsets.")
means = {}
for name in ("baseline", "retimed", "step-9", "step-10"):
    r = [x for x in runs if x["stage"] == "validation" and x["plan"] == name]
    if name == "baseline":
        control = indexed(r)
    assert len(r) == 100 and set(int(x["seed"]) for x in r) == set(range(101, 201))
    for x in r:
        for key in ("nb_vehicles", "cross_vehicles"):
            assert x[key] == control[x["seed"]][key]
        gap = {"baseline": 0, "retimed": 8, "step-9": 9, "step-10": 10}[name]
        assert all(float(x["offset_" + str(35 + i)]) == gap * i for i in range(5))
    assert (
        sum(int(x["nb_vehicles"]) for x in r) == 40045
        and sum(int(x["cross_vehicles"]) for x in r) == 38166
    )
    totals = next(
        x for x in summary if x["stage"] == "validation" and x["plan"] == name
    )
    vals = []
    for key in ("nb_seconds", "nb_scheduled_to_exit_s", "cross_seconds"):
        v = mean(r, key, key.split("_")[0] + "_vehicles")
        assert abs(v - float(totals[key])) < 1e-6
        vals.append(v)
    means[name] = vals[0]
    print(
        f"{name} across 100 seeds and 40,045 northbound trips, W35–39 {vals[0]:.4f} s, including approach {vals[1]:.4f} s. Across 38,166 cross trips {vals[2]:.4f} s."
    )
assert [round(means[k]) for k in ("baseline", "retimed", "step-9")] == [62, 32, 35]
minutes = [round(means[k] * 120 / 60) for k in ("baseline", "retimed")]
assert minutes == [124, 63]
print(
    "120 morning trips at the simulated means take 2 h 04 min vs 1 h 03 min, rounded to the minute."
)
dist = []
for idx, plan in enumerate(("baseline", "retimed")):
    d = json.loads(Path("traffic", plan + ".json").read_bytes())
    f = d["frames"]
    assert d["streets"] == pos and len(f) == 2101 and d["dt"] == 0.1
    for j in range(5):
        green = [i for i in range(100, 800) if f[i]["lights"][j] == "G"]
        assert len(green) == 340 and min(green) == 100 + j * 80 * idx
    cab = next(x for x in table("traffic/" + plan + ".csv") if x["id"] == "200081")
    assert (cab["type"], cab["entry"], cab["exit"]) == (
        "cab",
        "33.827",
        ["102.671", "66.500"][idx],
    )
    north = [
        c
        for c in f[600]["cars"]
        if d["vehicles"][str(c[0])][0] < 4 and 0 <= c[2] <= 315.153
    ]
    pair = (sum(c[3] < 0.5 for c in north), len(north))
    assert pair == [(57, 57), (0, 31)][idx]
    dist.append(next(c[2] for c in f[665]["cars"] if c[0] == 200081))
    print(
        f"{plan} frame 600 northbound vehicles under 0.5 m/s at one instant {pair[0]}/{pair[1]}. Cab 200081 recorded {cab['seconds']} s, {dist[-1]} m at 32.673 s."
    )
assert round(dist[1] - dist[0]) == 178 and dist[0] < pos[2] and dist[1] >= pos[-1]
print("Verified 178 m gap, before W37 vs at W39.")
for log, count in [("marker", 360), ("feature-marker", 345)]:
    p = Path("temp", log + ".log")
    if p.exists():
        rows = [
            line.split()
            for line in p.read_text().splitlines()
            if line.startswith("MARKER ")
        ]
        assert len(rows) == count * 2 and all(
            220 < float(r[3]) < 350 and 302 < float(r[4]) < 1000 for r in rows
        )
        assert all(
            x[1] == y[1] and x[5:] == y[5:] for x, y in zip(rows[::2], rows[1::2])
        )
        print(
            f"{log} both projected centers stay inside the tracked area for all {count} frames."
        )
if args.data_only:
    sys.exit(0)
cuts = {"120-mornings": 24, "manhattan": 24, "follow-the-cab": 12, "sixth-avenue": 30}
if args.rendered:
    files = sorted(Path("output").glob("*.mp4"))
    assert files, "No films found in output/"
else:
    files = [Path("docs/120-mornings.mp4")]
for filename in files:
    name = filename.stem
    sec = cuts[name]
    streams = json.loads(
        subprocess.check_output(
            ["ffprobe", "-v", "error", "-show_streams", "-of", "json", filename]
        )
    )["streams"]
    video, audio = streams
    assert (
        video["codec_name"],
        video["width"],
        video["height"],
        video["avg_frame_rate"],
        video["pix_fmt"],
        int(video["nb_frames"]),
    ) == ("h264", 1080, 1350, "30/1", "yuv420p", sec * 30)
    assert (audio["codec_name"], audio["channels"], audio["sample_rate"]) == (
        "aac",
        2,
        "48000",
    )
    assert all(abs(float(a["duration"]) - sec) < 0.025 for a in streams)
    cmd = [
        "ffmpeg",
        "-hide_banner",
        "-nostats",
        "-xerror",
        "-i",
        filename,
        "-vf",
        "freezedetect=n=-54dB:d=0.381,blackdetect=d=0.08",
        "-af",
        "ebur128=peak=true:framelog=verbose",
        "-f",
        "null",
        "-",
    ]
    log = subprocess.run(cmd, capture_output=True, text=True, check=True).stderr
    assert "black_start:" not in log
    holds = [float(t) for t in re.findall("freeze_start: ([0-9.]+)", log)]
    assert (
        (
            len(holds) == 2
            and all(abs(t - q) < 0.095 for t, q in zip(holds, [21.55, 25]))
        )
        if sec == 30
        else not holds
    )
    lufs = float(re.findall(r"I:\s+([0-9.-]+) LUFS", log)[-1])
    peak = float(re.findall(r"Peak:\s+([0-9.-]+) dBFS", log)[-1])
    assert -18 <= lufs <= -14 and peak <= -1
    print(
        f"{name} decoded {sec * 30} frames {sec} s, H.264 1080×1350 30 fps, AAC stereo, {lufs} LUFS peak {peak} dBFS. No black frames or unexpected holds."
    )
    print("SHA-256", hashlib.sha256(Path(filename).read_bytes()).hexdigest())
print("All checks passed.")
