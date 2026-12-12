"""Optional parity check for every timing on the web page. Requires Node.js and C++17."""

import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def main():
    import sys

    sys.path.insert(0, str(ROOT))
    from traffic.study import FILM, build, run

    total = 0
    with tempfile.TemporaryDirectory() as scratch:
        folder = Path(scratch)
        model = build(folder)
        for step in range(23):
            gap = step / 2
            run(model, FILM, 1, [gap * i for i in range(1, 5)], folder / "plan")
            subprocess.run(
                ["node", ROOT / "tests/replay.js", str(gap), folder / "plan.json"],
                check=True,
            )
            total += 1
    print(f"Verified {total} timing plans against fresh C++ exports.")


if __name__ == "__main__":
    main()
