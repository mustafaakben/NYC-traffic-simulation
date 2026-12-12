# The four blocks

[NYC Open Data’s Centerline dataset](https://data.cityofnewyork.us/City-Government/Centerline/inkn-q76z) supplies the street geometry. The four [original records](raw/2026-12-12-sixth-avenue.json) were retrieved on December 12, 2026. Their physical IDs, south to north, are 173024, 1013, 1014 and 1015.

From the repository root, run `python3 src/streets.py`. It reads the frozen records, checks the endpoints and lane counts, converts feet to meters and writes [sixth-avenue.csv](processed/sixth-avenue.csv). It prints the source query and digest. It only requests data from the city if the snapshot is absent.

| Field | Meaning |
| --- | --- |
| `street` | West cross street number |
| `y_m` | Distance north from West 35th Street, in meters |
| `lon`, `lat` | Centerline coordinates at the intersection, in decimal degrees |
| `next_block_m` | Length of the following block, rounded to a millimeter |
| `physicalid` | City identifier for that segment |

The final two fields are empty at West 39th Street because the model ends there. No other missing values are encoded. The four lengths total 315.153 meters.

The model straightens the avenue and places the intersections at these distances. Buildings and streetscape details are illustrative. Vehicle arrivals, lane behavior and signal timings are assumptions. The city records supply no observations of traffic speeds or signal phases.
