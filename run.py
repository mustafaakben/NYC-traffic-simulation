"""Compare two timing plans on identical traffic. No Python packages required."""

import argparse
import math
import os
import shutil
import tempfile
from pathlib import Path

from traffic.study import build, run, summarize


def duration(seconds):
    hours, minutes = divmod(round(seconds / 60), 60)
    return f"{hours} h {minutes:02d} min"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--gap",
        type=float,
        default=8,
        help="seconds between consecutive greens, 0 to 11 in tenths (default 8)",
    )
    parser.add_argument(
        "--seed", type=int, default=101, help="first traffic seed (default 101)"
    )
    parser.add_argument(
        "--runs",
        type=int,
        default=100,
        help="number of paired simulations (default 100)",
    )
    parser.add_argument(
        "--mornings",
        type=int,
        default=120,
        help="one trip a day for this many mornings (default 120)",
    )
    args = parser.parse_args()
    if not (0 <= args.gap <= 11 and math.isclose(10 * args.gap, round(10 * args.gap))):
        parser.error("Use a gap from 0 to 11 seconds in steps of 0.1.")
    if not (1 <= args.runs <= 1000 and 0 <= args.seed <= 1_000_000):
        parser.error("Use 1 to 1,000 runs and a seed from 0 to 1,000,000.")
    if args.mornings < 1:
        parser.error("Choose at least one morning.")
    if not shutil.which(os.environ.get("CXX", "c++")):
        parser.error("Install a C++17 compiler or point CXX to its executable.")

    with tempfile.TemporaryDirectory(prefix="sixth-avenue-") as scratch:
        model = build(Path(scratch))
        control = run(model, args.seed, args.runs, [0] * 4)
        comparison = run(
            model, args.seed, args.runs, [i * args.gap for i in range(1, 5)]
        )

    for a, b in zip(control, comparison):
        if any(a[k] != b[k] for k in ("seed", "nb_vehicles", "cross_vehicles")):
            raise RuntimeError("Mismatched trip cohorts")
    left, right = summarize(control), summarize(comparison)
    print(
        f"Sixth Avenue · {args.runs:,} paired {'run' if args.runs == 1 else 'runs'} · {left['nb_vehicles']:,} northbound trips"
    )
    print(f"{'Mean trip time':<34}{'All at once':>16}{f'{args.gap:g} s apart':>16}")
    for label, key in [
        ("W 35th to W 39th", "nb_seconds"),
        ("Including approach and entry", "nb_scheduled_to_exit_s"),
        ("Cross streets", "cross_seconds"),
    ]:
        print(f"{label:<34}{left[key]:>14.2f} s{right[key]:>14.2f} s")
    print()
    print(f"Estimated total for {args.mornings:,} morning trips on the four blocks")
    print(
        f"{duration(left['nb_seconds'] * args.mornings)} → {duration(right['nb_seconds'] * args.mornings)}"
    )
    print("Synthetic demand and signals. These are model estimates.")


if __name__ == "__main__":
    main()
