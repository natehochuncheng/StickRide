import math, requests, mapbox_vector_tile, pathlib, sys

# OSM data via OpenFreeMap/OpenMapTiles; regional roads are intentionally simplified.
if len(sys.argv) != 3:
    raise SystemExit(
        "Usage: python tools/build_regional_map.py detail.srmap output.srmap"
    )
from shapely.geometry import LineString, box
from pathlib import Path

z = 9
n = 2**z
bounds = box(113.75, 22.15, 114.65, 22.85)
features = []
for x in range(417, 420):
    for y in range(222, 224):
        path = (
            pathlib.Path(__import__("tempfile").gettempdir())
            / f"stickride-z{z}-{x}-{y}.pbf"
        )
        if not path.exists():
            r = requests.get(
                f"https://tiles.openfreemap.org/planet/latest/{z}/{x}/{y}.pbf",
                headers={
                    "User-Agent": "StickRide-map-builder/1.0 (github.com/natehochuncheng/StickRide)"
                },
                timeout=30,
            )
            r.raise_for_status()
            path.write_bytes(r.content)
        data = mapbox_vector_tile.decode(path.read_bytes())
        layer = data.get("transportation", {})
        extent = layer.get("extent", 4096)
        for feat in layer.get("features", []):
            if feat["properties"].get("class") not in (
                "motorway",
                "trunk",
                "primary",
                "secondary",
            ):
                continue
            geom = feat["geometry"]
            linegroups = (
                [geom["coordinates"]]
                if geom["type"] == "LineString"
                else geom["coordinates"] if geom["type"] == "MultiLineString" else []
            )
            for group in linegroups:
                if len(group) < 2:
                    continue
                coords = []
                for vx, vy in group:
                    lon = (x + vx / extent) / n * 360 - 180
                    tile_y = (y + 1 - vy / extent) / n
                    lat = math.degrees(math.atan(math.sinh(math.pi * (1 - 2 * tile_y))))
                    coords.append((lon, lat))
                line = LineString(coords).intersection(bounds)
                if line.is_empty:
                    continue
                if line.geom_type == "LineString":
                    features.append(line)
                elif line.geom_type == "MultiLineString":
                    features.extend(line.geoms)

lines = Path(sys.argv[1]).read_text(encoding="ascii").splitlines()
selected = [
    line.simplify(0.0005, preserve_topology=False)
    for line in features
    if line.length >= 0.02
]
for line in selected:
    for i, (lon, lat) in enumerate(line.coords):
        lines.append(f"{round(lat*1000000)},{round(lon*1000000)},4,{int(i==0)}")
if len(lines) > 12000:
    raise RuntimeError(f"{len(lines)} vertices exceeds limit")
output = Path(sys.argv[2])
output.write_text("\n".join(lines) + "\n", encoding="ascii")
print(
    "regional lines",
    len(selected),
    "total vertices",
    len(lines),
    "bytes",
    output.stat().st_size,
    flush=True,
)
