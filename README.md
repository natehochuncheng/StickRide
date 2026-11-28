# StickRide

StickRide is an experimental open-source breadcrumb cycling computer for the M5Stack StickS3. It is intended to explore useful, self-hosted route following on compact hardware without an SD card, a GPS module, a cloud account or paid mapping API. It is a prototype, not a certified navigation or safety device.

## Features

- Local route import from GPX tracks (`trkpt`) or routes (`rtept`), including Ride with GPS GPX exports; browser-side XML parsing, coordinate validation and a 1,000-point limit.
- Persistent route in onboard flash, with a fictional bundled sample and an independent, clearly marked simulation.
- Offline vector roads, route and position marker, with four zoom levels; nearest-segment progress, remaining distance and off-route indication.
- Speed and live position from NMEA RMC/GGA sent over UDP by a compatible phone app; stale fixes are hidden after five seconds.
- A per-device Wi-Fi password saved on the device for automatic phone reconnection. No internet connection is required for operation.

## Hardware and setup

An M5Stack StickS3, USB-C data cable and a computer with PlatformIO are required. The board has a 135 × 240 screen, ESP32-S3, 8 MB flash and 8 MB PSRAM. An iPhone and compatible NMEA streaming app are optional for live GPS. A USB power source or charged internal battery is required.

Install PlatformIO Core, then from the project directory run:

```sh
pio run
pio run -t upload --upload-port COM5
pio device monitor --port COM5 --baud 115200
```

Replace COM5 with the detected port. On Windows `python -m platformio` can replace `pio`. Uploading replaces existing firmware. On first initialization, an unmountable filesystem partition is formatted; preserve any needed board data before installation. Once initialized, a mount failure is reported rather than automatically formatting again. If automatic upload fails, follow the [manufacturer's download-mode instructions](https://docs.m5stack.com/en/core/StickS3). Do not erase the entire flash unless necessary.

## Use

The screen starts in live GPS mode with navigation stopped. With a recent phone fix it shows the actual position; without a fix it shows the route start in gray and says `GPS WAIT`. Short-press the blue front button (A) to cycle four zoom levels: approximately 1,200, 600, 300 and 150 metres across. Double-press A to cycle the map, metrics, connection details and route overview. Hold A to start or stop navigation; starting selects the 300-metre view. The position marker follows the phone's measured GPS position, and route progress is calculated from that position. The side application button (B) also changes pages; holding B switches between live mode and the labeled **SIMULATION** fallback. Do not confuse it with the separate power/reset button. In simulation, the marker advances at a fixed synthetic speed only after navigation starts.

The map is north-up. An installed offline road extract appears underneath the route. Once navigation starts, the metrics page reports speed, remaining distance, percent and whether the closest route segment is more than 50 m away. The device is an experimental breadcrumb display; it does not provide road-level directions.

For a route import, cycle to the connection page, join Wi-Fi **StickRide** using the displayed password, open `http://192.168.4.1/`, select a GPX file and choose Import route. The browser validates XML and sends coordinates to the board; the device validates them again and saves the route. A new route survives restart when flash storage is available. The browser evenly samples files with more than 1,000 points; exported GPX with very large point counts should be reviewed or simplified before import. Malformed and unsupported files are rejected. The web portal works locally and does not upload a route to a remote server.

For iPhone GPS, connect the iPhone to the StickRide Wi-Fi network and configure an NMEA streaming app such as GPS2IP Lite to **UDP client** (UDP push) to `192.168.4.1`, port `10110`, sending RMC and/or GGA. Grant location access as required by the app and leave the device in the default live mode and hold A to start navigation. In GPS2IP Lite, choose Connection Method → UDP client, set its destination IP and port, enable RMC or GGA, and enable the app. Grant location and local-network access. The phone may warn that the access point has no internet. GPS2IP's precise interface and background behavior depend on its version and iOS settings. A valid recent fix is needed; the UI displays GPS WAIT/STALE otherwise. A speed value is shown when an RMC speed is available. A connected iPhone running GPS2IP Lite has sent valid updates to the board; field reliability and background operation remain untested.

The access point uses WPA with a device-generated password retained across reboots, but HTTP and UDP are unencrypted inside the local network; anyone connected can replace the route or spoof GPS. Use in trusted surroundings. No personal routes or GPS data are included in this repository. Importing stores the selected route on device flash until replaced.

In the development session, GPS2IP Lite imposed a four-minute trial limit. Longer rides require a compatible sender without that limit. External GPS hardware is not yet supported by this firmware.

## Architecture and limitations

See [architecture](docs/architecture.md) and [research and attribution](docs/research.md). Offline road detail depends on the installed extract. The development board has detailed roads only near the test route and a heavily simplified Shenzhen/Hong Kong main-road overview, not a complete city street map. Navigation uses a planar approximation appropriate to short local routes. It has no on-device route planning, turn cues, street labels, elevation, battery gauge, ride recording or sensor support. Track segments are joined in order. Crossings and parallel roads can cause progress to jump, off-route is distance-only, and simulation loops. It does not handle routes crossing the antimeridian or near the poles correctly. A Wi-Fi disconnect, stale GPS, app suspension or poor satellite reception stops live updates. Fix freshness is measured from receipt, so old fixes buffered by a sender can appear current. Use a separate trusted navigation method and obey local traffic rules.

## Offline road maps

The device stores one local road extract. The portal accepts `.srmap` files up to 100 KB. Larger maps (up to 500 KB and 12,000 vertices) can be streamed over USB using `python tools/upload_map.py COM5 roads.srmap`; install `pyserial` first and select the correct port. A validated map replaces the previous map.

To prepare a map, obtain OpenStreetMap highway ways as Overpass JSON with `out geom`, then run `python tools/osm_to_map.py input.json roads.srmap`. `tools/build_regional_map.py` can add a deliberately sparse Shenzhen/Hong Kong main-road overview to a detailed extract; it requires `requests`, `shapely` and `mapbox-vector-tile`. The regional overview uses low-zoom OpenFreeMap tiles, omits short segments, and is not a complete street map. Map data © OpenStreetMap contributors (ODbL); regional tiles © OpenMapTiles, served by OpenFreeMap. Follow their attribution and distribution terms.

## Verification

See [validation](docs/validation.md) for actual build, device, and test results. The presence of a feature in source does not imply it has been tested on hardware.

## Roadmap

Improve geometry simplification and multi-segment handling; prevent progress jumps at crossings; add route-management controls, battery status, robust GPS diagnostics, optional maneuver hints, and broader real-world testing.

## License

MIT for StickRide source; third-party dependencies retain their own licenses, including LGPL-2.1-or-later for TinyGPSPlus. See [attribution](docs/research.md).


## Tests

Host geometry checks: `g++ -std=c++17 -Iinclude src/Navigation.cpp test/navigation_test.cpp -o nav-test && ./nav-test`. Browser import checks: install Python Playwright and a Chromium browser, set `STICKRIDE_BROWSER` to a browser executable if needed, then run `python test/portal_test.py`. The browser tests mock the network endpoint; physical-device upload tests are listed separately in validation.
