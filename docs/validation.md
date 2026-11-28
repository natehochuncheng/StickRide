# Validation record

Date: 2026-11-28. Results below describe this development board and test session; they are not a general field certification.

- Windows detected USB serial COM5. Espressif esptool identified ESP32-S3-PICO-1 revision 0.2, embedded 8 MB flash and 8 MB PSRAM.
- Original flash was read before development. Firmware uploads succeeded with verification hashes, without a full-chip erase.
- PlatformIO espressif32 6.12.0 and Arduino 2.0.17 built the firmware. The board reported 240 × 135, about 8 MB usable PSRAM, working display buffer, mounted LittleFS and started Wi-Fi access point. The user confirmed the diagnostic display and the sample route display.
- The user pressed the front key; a serial event was observed. A later one-second front-key hold changed the running firmware to live mode. The separate side application key has not been independently verified; a side-button attempt reset the device.
- A laptop joined the access point and fetched the portal (HTTP 200). Invalid coordinate data received HTTP 400; valid CSV received HTTP 200. After a reboot, a 3-point saved route was still loaded. A real browser selected the bundled GPX and the physical board acknowledged saving six points; malformed XML was rejected in the browser.
- Host C++ geometry tests passed. Chromium browser tests using a mocked endpoint passed for GPX track, route and malformed XML.
- A laptop sent synthetic NMEA RMC over UDP; the physical device reported a valid fix. Separately, an iPhone running GPS2IP Lite in UDP client mode sent valid updates; the physical device reported `mode=LIVE gps=1`. Actual coordinates were not recorded. The user saw the yellow current-position marker; the fictional London route was far from the phone, so the two were not visually coincident. No outdoor ride or live route-following accuracy test was performed.
- Tests do not establish battery runtime, background iOS reliability, riding vibration resistance, waterproofing, route progress at crossings, or reliable alerts in traffic.

## Updated live-mode and local route test

The updated firmware boots in live mode with navigation stopped, and uses a gray start marker while waiting for a fix. A 39-point, approximately 1.95 km public-landmark test route was generated with BRouter's trekking profile from OpenStreetMap data, starting near the mapped East Gate of CUHK-Shenzhen and ending in the Shenzhen Universiade Sports Centre area. A candidate containing steps and one containing a private gate were rejected. The selected route has not been ground-checked; its access and safety must be checked on site. The GPX was kept outside this repository and imported through the real browser-to-device workflow. This is map-derived route geometry, not a recorded ride or authoritative navigation. Sources: [BRouter](https://brouter.de/brouter/online.html), [OpenStreetMap](https://www.openstreetmap.org/copyright), and [CUHK-Shenzhen East Gate instructions](https://intladmissions.cuhk.edu.cn/sites/default/files/2025-09/Visit%20CUHK-Shenzhen%20on%20Weekdays_Fall%202025.pdf).

The final updated firmware passed a clean PlatformIO build; host geometry and browser parsing tests also passed again. Earlier phone GPS results were on the preceding build; see the latest device status for whether the phone is connected after the update.

## Map and interface update

A detailed local OpenStreetMap road extract and a simplified Shenzhen/Hong Kong arterial overview (10,401 vertices total) were installed on the development board over USB. Invalid map data was rejected, and the screen framebuffer showed roads, intersections, the route and a gray route-start marker while GPS was unavailable. Four distinct zoom frames were captured using a temporary diagnostic build. The front button was observed generating a zoom event; live phone GPS and navigation start were verified on the preceding firmware. Full city street coverage, an outdoor ride with the new map, the side key and road-level navigation remain unverified.
