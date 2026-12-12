"""Pack the two independent vehicle exports for the GPU renderer."""

import hashlib
import json
import struct
from pathlib import Path

p = Path("temp")
p.mkdir(exist_ok=True)


def flow(k):
    source = Path("traffic", k + ".json")
    data = json.loads(source.read_bytes())
    print(k, hashlib.sha256(source.read_bytes()).hexdigest())
    v = {int(i): a for i, a in data["vehicles"].items()}
    with (p / (k + ".bin")).open("wb") as f:
        f.write(struct.pack("<ii", len(v), len(data["frames"])))
        for i, (lane, typ, length, width, col) in sorted(v.items()):
            c = ["cab", "sedan", "suv", "van", "truck"].index(typ)
            if i == 200081:
                c = 5
            f.write(struct.pack("<iiii2f", i, lane, c, int(col[1:], 16), length, width))
        for frame in data["frames"]:
            sig = frame["lights"] + frame["cross"]
            assert set(sig) <= set("GYR")
            f.write(struct.pack("<i10sx", len(frame["cars"]), sig.encode("ascii")))
            for car in frame["cars"]:
                f.write(struct.pack("<i3fi", *car))


for k in ("baseline", "retimed"):
    flow(k)
