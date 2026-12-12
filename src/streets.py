"""Freeze the four public centerline records, keeping query and checksums reproducible."""

import csv
import hashlib
import json
import urllib.parse
import urllib.request
from pathlib import Path

ids = (173024, 1013, 1014, 1015)
url = "https://data.cityofnewyork.us/resource/inkn-q76z.json?" + urllib.parse.urlencode(
    {
        "$where": "physicalid in (" + ",".join(map(str, ids)) + ")",
        "$order": "physicalid",
    }
)
src = Path("data/raw/2026-12-12-sixth-avenue.json")
if not src.exists():
    raw = urllib.request.urlopen(url, timeout=30).read()
    assert len(json.loads(raw)) == 4
    src.write_bytes(raw)
print(url)
print(hashlib.sha256(src.read_bytes()).hexdigest())
d = {int(a["physicalid"]): a for a in json.loads(src.read_bytes())}
with Path("data/processed/sixth-avenue.csv").open("w", newline="") as f:
    w = csv.writer(f, lineterminator="\n")
    w.writerow(["street", "y_m", "lon", "lat", "next_block_m", "physicalid"])
    total = 0
    for i, k in enumerate(ids):
        r = d[k]
        a, b = r["the_geom"]["coordinates"][0][0], r["the_geom"]["coordinates"][0][-1]
        if i:
            assert a == prev
        block = round(float(r["segmentlength"]) * 0.3048, 3)
        assert (
            r["trafdir"] == "FT"
            and r["number_travel_lanes"] == "4"
            and r["stname_label"] == "AVE OF THE AMERICAS"
        )
        w.writerow([35 + i, round(total, 3), *a, block, k])
        total += block
        prev = b
    w.writerow([39, round(total, 3), *b, "", ""])
assert round(total, 3) == 315.153
print(Path("data/processed/sixth-avenue.csv").read_text())
