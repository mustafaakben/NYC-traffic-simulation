"""Regenerate and compare Midtown traffic artifacts with the Python standard library."""

import argparse
import csv
import json
import os
import random
import shutil
import subprocess
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROUTE = [
    "vehicles",
    "seconds",
    "stops",
    "below_half_mps_s",
    "no_stop_share",
    "scheduled_to_exit_s",
    "admission_wait_s",
]
AUDIT = [
    "red_entries",
    "conflict_ticks",
    "blocked_box_ticks",
    "overlap_ticks",
    "deferred_lane_ticks",
    "unfinished",
    "hard_brake_ticks",
]
KEYS = [
    "seed",
    *[f"offset_{x}" for x in range(35, 40)],
    *[f"{road}_{key}" for road in ["nb", "cross"] for key in ROUTE],
    *AUDIT,
    "min_gap_m",
    "peak_brake_mps2",
]
FILM = 313


def require(condition, explanation):
    if not condition:
        raise RuntimeError(explanation)


def run(model, start, count, offsets, export=None):
    cmd = [str(model), str(start), str(count), "4.2", *map(str, offsets)]
    if export:
        cmd.append(str(export))
    raw = subprocess.check_output(cmd, text=True)
    records = []
    for line in csv.reader(raw.splitlines()):
        require(len(line) == len(KEYS), "Unexpected simulator row length")
        record = dict(zip(KEYS, map(float, line)))
        for key in ["seed", "nb_vehicles", "cross_vehicles", *AUDIT]:
            record[key] = int(record[key])
        require(
            all(record[key] == 0 for key in AUDIT if key != "deferred_lane_ticks"),
            f"Simulator check failed for {record}",
        )
        records.append(record)
    require(len(records) == count, "Incomplete seed range")
    return records


def summarize(rows):
    summary = {"seeds": len(rows)}
    total_seconds = 0.0
    total_trips = 0
    for road in ["nb", "cross"]:
        n = f"{road}_vehicles"
        summary[n] = sum(r[n] for r in rows)
        for key in ROUTE[1:]:
            metric = f"{road}_{key}"
            summary[metric] = sum(r[n] * r[metric] for r in rows) / summary[n]
        total_seconds += summary[n] * summary[f"{road}_scheduled_to_exit_s"]
        total_trips += summary[n]
    summary["all_scheduled_to_exit_s"] = total_seconds / total_trips
    summary["seeds_with_source_queue"] = sum(r["deferred_lane_ticks"] > 0 for r in rows)
    for key in AUDIT:
        summary[key] = sum(r[key] for r in rows)
    summary["min_gap_m"] = min(r["min_gap_m"] for r in rows)
    summary["peak_brake_mps2"] = max(r["peak_brake_mps2"] for r in rows)
    return summary


def save(file, rows):
    with file.open("w", newline="") as handle:
        writer = csv.DictWriter(handle, fieldnames=rows[0], lineterminator="\n")
        writer.writeheader()
        for row in rows:
            writer.writerow(
                {k: round(v, 8) if isinstance(v, float) else v for k, v in row.items()}
            )


def inspect_film(folder):
    catalogs, arrivals, highlights = [], [], []
    for plan, shift in [("baseline", 0), ("retimed", 8)]:
        data = json.loads((folder / f"{plan}.json").read_text())
        types = {int(k): v for k, v in data["vehicles"].items()}
        catalogs.append(types)
        require(len(data["frames"]) == 2101 and data["dt"] == 0.1, "Frame count")
        with (folder / f"{plan}.csv").open() as handle:
            trips = {int(r["id"]): r for r in csv.DictReader(handle)}
        arrivals.append(
            {k: (v["scheduled"], v["type"], v["lane"]) for k, v in trips.items()}
        )
        previous = {}
        for tick, frame in enumerate(data["frames"]):
            phase = [(tick - 100 - i * shift * 10) % 700 for i in range(5)]
            main = "".join("G" if p < 340 else "Y" if p < 370 else "R" for p in phase)
            side = "".join(
                "G" if 400 <= p < 640 else "Y" if 640 <= p < 670 else "R" for p in phase
            )
            require(frame["lights"] == main and frame["cross"] == side, "Signal clock")
            current = {}
            stopped = 0
            for ident, x, y, speed, brake in frame["cars"]:
                lane, _, length, width, _ = types[ident]
                require(
                    ident not in current and speed >= 0 and brake in [0, 1], "Car state"
                )
                if lane < 4:
                    require(abs(x - (3.3 * lane - 4.95)) < 0.001, "Avenue alignment")
                    p = y
                    stopped += int(0 <= y <= 315.153 and speed < 0.5)
                else:
                    i = (lane - 4) // 2
                    require(
                        abs(y - data["streets"][i] - (lane % 2 - 0.5) * 3.3) < 0.001,
                        "Cross street alignment",
                    )
                    p = x if i % 2 else -x
                if ident in previous:
                    last, v = previous[ident]
                    require(
                        abs(p - last - 0.05 * (speed + v)) < 0.0011,
                        "Position integration",
                    )
                current[ident] = (p, speed)
            previous = current
            if tick == 600:
                require(
                    stopped == (57 if plan == "baseline" else 0), "Queue count at 60 s"
                )
        for ident in [200081, 200073, 74, 300073, 79, 200075, 300075]:
            highlights.append({"plan": plan, **trips[ident]})
    require(arrivals[0] == arrivals[1], "Replay demand differs")
    for ident in catalogs[0].keys() & catalogs[1].keys():
        require(catalogs[0][ident] == catalogs[1][ident], "Vehicle metadata changed")
    save(folder / "cabs.csv", highlights)


def build(folder):
    """Build the standalone engine once inside a disposable directory."""
    model = folder / ("model.exe" if os.name == "nt" else "model")
    subprocess.run(
        [
            os.environ.get("CXX", "c++"),
            "-std=c++17",
            "-O3",
            "-Wall",
            "-Wextra",
            str(HERE / "model.cpp"),
            "-o",
            str(model),
        ],
        env={**os.environ, "TMPDIR": str(folder)},
        check=True,
    )
    return model


def experiment(folder):
    model = build(folder)
    all_rows, summaries = [], []

    def add(stage, name, rows):
        tag = {"stage": stage, "plan": name}
        if name != "independent":
            require(not any(r["deferred_lane_ticks"] for r in rows), "Source delay")
        all_rows.extend({**tag, **r} for r in rows)
        summary = {**tag, **summarize(rows)}
        summaries.append(summary)
        return summary["all_scheduled_to_exit_s"]

    def steps(size):
        return [i * size for i in range(1, 5)]

    scores = {}
    for step in [0, *[n / 2 for n in range(10, 23)]]:
        scores[step] = add("tuning", f"step-{step:g}", run(model, 1, 12, steps(step)))
    selected = min(scores, key=scores.get)
    require(selected == 8, "Tuning outcome changed")

    expected = None
    for name, step in [
        ("baseline", 0),
        ("retimed", selected),
        ("step-9", 9),
        ("step-10", 10),
        ("independent", None),
    ]:
        if step is None:
            rng = random.Random(20261212)
            rows = [
                run(model, seed, 1, [rng.randrange(700) / 10 for _ in range(4)])[0]
                for seed in range(101, 201)
            ]
        else:
            rows = run(model, 101, 100, steps(step))
        roster = [(r["seed"], r["nb_vehicles"], r["cross_vehicles"]) for r in rows]
        if expected is None:
            expected = roster
        require(roster == expected, "Different cohorts")
        add("validation", name, rows)
    for name, step in [("baseline", 0), ("retimed", selected)]:
        add("film", name, run(model, FILM, 1, steps(step), folder / name))
    save(folder / "runs.csv", all_rows)
    save(folder / "summary.csv", summaries)
    inspect_film(folder)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--create", action="store_true", help="Create absent outputs only"
    )
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(dir=HERE, prefix="replay-") as scratch:
        folder = Path(scratch)
        experiment(folder)
        for src in sorted(folder.iterdir()):
            if src.suffix not in [".json", ".csv"]:
                continue
            dest = HERE / src.name
            if not dest.exists() and args.create:
                shutil.copyfile(src, dest)
            require(
                dest.exists() and src.read_bytes() == dest.read_bytes(),
                f"Missing or changed output {src.name}",
            )
            print(f"Verified {src.name}")


if __name__ == "__main__":
    main()
