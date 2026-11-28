"""Convert Overpass JSON `out geom` highway ways into StickRide's offline map format.

Usage: python tools/osm_to_map.py overpass.json roads.srmap
Data is copyright OpenStreetMap contributors and licensed under ODbL.
"""

import json
import sys
from pathlib import Path

major = {"motorway", "trunk", "primary", "secondary", "primary_link", "secondary_link"}
minor = {"tertiary", "tertiary_link", "residential", "unclassified", "service"}
paths = {"cycleway", "path", "footway", "pedestrian"}
ways = json.loads(Path(sys.argv[1]).read_text(encoding="utf-8"))["elements"]
lines = []
for way in ways:
    highway = way.get("tags", {}).get("highway")
    kind = (
        1
        if highway in major
        else 2 if highway in minor else 3 if highway in paths else None
    )
    points = way.get("geometry", [])
    if kind is None or len(points) < 2:
        continue
    for i, point in enumerate(points):
        lat, lon = round(point["lat"] * 1_000_000), round(point["lon"] * 1_000_000)
        lines.append(f"{lat},{lon},{kind},{int(i == 0)}")
if len(lines) > 3000:
    raise SystemExit(f"{len(lines)} vertices exceeds 3000; use a smaller extract")
Path(sys.argv[2]).write_text("\n".join(lines) + "\n", encoding="ascii")
print(f"{len(lines)} vertices")
