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
