# Research and attribution

- [M5Stack StickS3 hardware](https://docs.m5stack.com/en/core/StickS3): ESP32-S3-PICO-1, 8 MB flash, 8 MB PSRAM, 135 x 240 ST7789 screen, two application keys, 2.4 GHz Wi-Fi.
- [M5Unified](https://github.com/m5stack/M5Unified): MIT; device abstraction and display library. [M5UnitUnified configuration](https://github.com/m5stack/M5UnitUnified/blob/main/platformio.ini) provides the generic S3 PlatformIO settings. M5GFX is a dependency; see its license in the dependency source.
- [TinyGPSPlus](https://github.com/mikalhart/TinyGPSPlus): LGPL-2.1-or-later, Copyright Mikal Hart and contributors; NMEA parser, installed as a library dependency. Obtain corresponding source and license from the linked repository. Distributors of binaries must comply with the library's LGPL terms, including providing the required relinking materials.
- [grapeot/m5stack-sticks3-skill](https://github.com/grapeot/m5stack-sticks3-skill): MIT; board development reference, not included.
- [M5StickS3_Demo](https://github.com/mongonta0716/M5StickS3_Demo): MIT; hardware example, not included.
- [ESP32-Bike-Computer](https://github.com/Miloszxx/ESP32-Bike-Computer): no GitHub-detected license; uses external GPS and SD, not included.
- [BLE-trail-navigation](https://github.com/alexanderlavrushko/BLE-trail-navigation): no GitHub-detected license; iOS plus BLE drawing protocol for other hardware, not included.
- [bike-navigation](https://github.com/mattpidden/bike-navigation): MIT; different display and phone app architecture, not included.
- [BikeESP](https://github.com/Dmitra/BikeESP): MIT; external GPS and display, not included.

GPS2IP's [App Store description](https://apps.apple.com/us/app/gps-2-ip/id408625926) documents UDP NMEA transmission. An iOS app is not bundled. Browser geolocation generally requires a secure context; the local HTTP portal is used only for importing routes, not GPS. BLE requires a compatible companion and was not selected for this prototype.

Road geometry is © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), ODbL. The regional overview uses vector tiles © [OpenMapTiles](https://openmaptiles.org/), served by [OpenFreeMap](https://openfreemap.org/). Map extracts are not included in this repository.
