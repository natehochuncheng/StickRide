#include "Screen.h"
#include <M5Unified.h>
#include <math.h>

namespace {
M5Canvas canvas(&M5.Display);
constexpr uint16_t BG = 0x0884;
constexpr uint16_t PANEL = 0x10E7;
constexpr uint16_t MAP_BG = 0x1928;
constexpr uint16_t WHITE = 0xFFFF;
constexpr uint16_t MUTED = 0x8CB2;
constexpr uint16_t AQUA = 0x4F7A;
constexpr uint16_t AMBER = 0xFD04;
constexpr uint16_t ROAD_MAJOR = 0x9CF3;
constexpr uint16_t ROAD_MINOR = 0x632C;
constexpr uint16_t ROAD_PATH = 0x4249;

void text(const char *value, int x, int y, uint16_t color = WHITE) {
  canvas.setTextColor(color);
  canvas.drawString(value, x, y);
}

void header(const ScreenState &s, const char *section) {
  canvas.fillScreen(BG);
  canvas.fillRect(0, 0, 240, 22, PANEL);
  canvas.fillRect(0, 0, 3, 22, AQUA);
  canvas.setFont(&fonts::Font2);
  text("STICKRIDE", 8, 3);
  canvas.setFont(&fonts::Font0);
  text(section, 98, 8, MUTED);
  const bool valid = s.live || s.simulation;
  canvas.fillCircle(174, 11, 3, valid ? AQUA : AMBER);
  const char *status = s.simulation ? "SIM"
                       : s.live     ? (s.started ? "NAV GPS" : "GPS READY")
                                    : "GPS WAIT";
  text(status, 181, 8, valid ? WHITE : AMBER);
}

void footer(const ScreenState &s) {
  canvas.fillRect(0, 119, 240, 16, PANEL);
  canvas.setFont(&fonts::Font0);
  if (!s.started) {
    text("HOLD FRONT BUTTON TO START", 8, 123, WHITE);
  } else if (!s.simulation && !s.live) {
    text("WAITING FOR PHONE GPS", 8, 123, AMBER);
  } else if (s.navigation.offRoute > 50) {
    canvas.fillCircle(10, 127, 3, AMBER);
    text("OFF ROUTE", 18, 123, AMBER);
    char distance[32];
    snprintf(distance, sizeof(distance), "%.0f m from route", s.navigation.offRoute);
    text(distance, 96, 123, MUTED);
  } else {
    text("ON ROUTE", 8, 123, AQUA);
    text("A: ZOOM  2xA: PAGE", 96, 123, MUTED);
  }
}

void metric(const char *label, const char *value, int x, int y) {
  canvas.setFont(&fonts::Font0);
  text(label, x, y, MUTED);
  canvas.setFont(&fonts::Font2);
  text(value, x, y + 10, WHITE);
}

void drawMap(const ScreenState &s) {
  constexpr int left = 5, top = 26, width = 150, height = 88;
  canvas.fillRoundRect(left, top, width, height, 4, MAP_BG);
  double minLat = s.route[0].lat, maxLat = minLat, minLon = s.route[0].lon, maxLon = minLon;
  for (size_t i = 1; i < s.count; ++i) {
    minLat = min(minLat, s.route[i].lat);
    maxLat = max(maxLat, s.route[i].lat);
    minLon = min(minLon, s.route[i].lon);
    maxLon = max(maxLon, s.route[i].lon);
  }
  const int zoomMeters[] = {1200, 600, 300, 150};
  if (s.page == 0 && (s.simulation || s.live || s.started)) {
    const double c = max(cos(s.position.lat * 3.141592653589793 / 180), 0.01);
    const double lonHalf = zoomMeters[s.zoom] / (2.0 * 111320.0 * c);
    const double latHalf = zoomMeters[s.zoom] * height / width / (2.0 * 111320.0);
    minLat = s.position.lat - latHalf;
    maxLat = s.position.lat + latHalf;
    minLon = s.position.lon - lonHalf;
    maxLon = s.position.lon + lonHalf;
  }
  const double latSpan = max(maxLat - minLat, 0.00001), lonSpan = max(maxLon - minLon, 0.00001);
  const double cosine = max(cos((minLat + maxLat) * 0.5 * 3.141592653589793 / 180), 0.01);
  const double scale = min((width - 18.0) / (lonSpan * cosine), (height - 18.0) / latSpan);
  const double centerLat = (minLat + maxLat) / 2, centerLon = (minLon + maxLon) / 2;
  auto x = [&](GeoPoint p) {
    return static_cast<int>(
        max(-20000.0, min(20000.0, left + width / 2.0 + (p.lon - centerLon) * cosine * scale)));
  };
  auto y = [&](GeoPoint p) {
    return static_cast<int>(
        max(-20000.0, min(20000.0, top + height / 2.0 - (p.lat - centerLat) * scale)));
  };
  auto visible = [&](int x1, int y1, int x2, int y2) {
    return !(x1 < left && x2 < left) && !(x1 > left + width && x2 > left + width) &&
           !(y1 < top && y2 < top) && !(y1 > top + height && y2 > top + height);
  };
  canvas.setClipRect(left, top, width, height);
  for (size_t i = 1; i < s.roadCount; ++i) {
    const RoadVertex &v = s.roads[i], &prev = s.roads[i - 1];
    if (v.startsWay)
      continue;
    GeoPoint a{prev.latMicro / 1000000.0, prev.lonMicro / 1000000.0};
    GeoPoint b{v.latMicro / 1000000.0, v.lonMicro / 1000000.0};
    int x1 = x(a), y1 = y(a), x2 = x(b), y2 = y(b);
    if (!visible(x1, y1, x2, y2))
      continue;
    uint16_t color = (v.kind == 1 || v.kind == 4) ? ROAD_MAJOR
                     : v.kind == 2                ? ROAD_MINOR
                                                  : ROAD_PATH;
    if (v.kind == 1)
      canvas.drawLine(x1, y1 + 1, x2, y2 + 1, color);
    canvas.drawLine(x1, y1, x2, y2, color);
  }
  for (size_t i = 1; i < s.count; ++i) {
    int x1 = x(s.route[i - 1]), y1 = y(s.route[i - 1]), x2 = x(s.route[i]), y2 = y(s.route[i]);
    if (!visible(x1, y1, x2, y2))
      continue;
    canvas.drawLine(x1, y1 + 1, x2, y2 + 1, 0x028F);
    canvas.drawLine(x1, y1 - 1, x2, y2 - 1, 0x028F);
    canvas.drawLine(x1, y1, x2, y2, AQUA);
  }
  canvas.fillCircle(x(s.route[s.count - 1]), y(s.route[s.count - 1]), 3, AMBER);
  canvas.fillCircle(x(s.position), y(s.position), 6, BG);
  canvas.fillCircle(x(s.position), y(s.position), 4, WHITE);
  canvas.fillCircle(x(s.position), y(s.position), 2, (s.live || s.simulation) ? AQUA : MUTED);
  canvas.clearClipRect();
  canvas.setFont(&fonts::Font0);
  char zoomLabel[16];
  if (s.page == 3)
    snprintf(zoomLabel, sizeof(zoomLabel), "OVERVIEW");
  else
    snprintf(zoomLabel, sizeof(zoomLabel), "Z%d %dm", s.zoom + 1, zoomMeters[s.zoom]);
  text(zoomLabel, left + 4, top + 4, WHITE);
  text(s.mapCoversPosition ? "OSM DETAIL"
       : s.regionalMap     ? "REGIONAL"
                           : "NO MAP",
       left + 4, top + height - 11, MUTED);
  text("N", left + width - 10, top + 4, WHITE);
}

void drawSidebar(const ScreenState &s) {
  char number[24];
  canvas.setFont(&fonts::Font0);
  text("SPEED", 164, 29, MUTED);
  canvas.setFont(&fonts::Font4);
  if (s.simulation && s.started)
    snprintf(number, sizeof(number), "14.4");
  else if (s.live && s.speedValid)
    snprintf(number, sizeof(number), "%.1f", min(s.speedKmph, 999.0));
  else
    snprintf(number, sizeof(number), "--");
  text(number, 162, 40, WHITE);
  canvas.setFont(&fonts::Font0);
  text("km/h", 164, 68, MUTED);
  if (s.started && (s.simulation || s.live))
    snprintf(number, sizeof(number), "%.2f km", s.navigation.remaining / 1000.0);
  else
    snprintf(number, sizeof(number), "-- km");
  metric("DIST LEFT", number, 164, 82);
  canvas.fillRoundRect(164, 108, 69, 4, 2, 0x3168);
  if (s.started && (s.simulation || s.live)) {
    int progress = static_cast<int>(max(0.0, min(1.0, s.navigation.fraction)) * 69);
    if (progress > 0)
      canvas.fillRoundRect(164, 108, progress, 4, 2, AQUA);
  }
}

void drawData(const ScreenState &s) {
  char number[24];
  canvas.fillRoundRect(5, 26, 145, 88, 4, PANEL);
  canvas.fillRoundRect(155, 26, 80, 88, 4, PANEL);
  canvas.setFont(&fonts::Font0);
  text("CURRENT SPEED", 13, 33, MUTED);
  canvas.setFont(&fonts::Font4);
  if (s.simulation && s.started)
    snprintf(number, sizeof(number), "14.4");
  else if (s.live && s.speedValid)
    snprintf(number, sizeof(number), "%.1f", min(s.speedKmph, 999.0));
  else
    snprintf(number, sizeof(number), "--");
  text(number, 13, 50, WHITE);
  canvas.setFont(&fonts::Font2);
  text("km/h", 96, 61, MUTED);
  if (s.started && (s.live || s.simulation))
    snprintf(number, sizeof(number), "%.2f km", s.navigation.remaining / 1000.0);
  else
    snprintf(number, sizeof(number), "-- km");
  metric("REMAINING", number, 163, 33);
  if (s.started && (s.live || s.simulation))
    snprintf(number, sizeof(number), "%.0f%%", s.navigation.fraction * 100);
  else
    snprintf(number, sizeof(number), "--%%");
  metric("COMPLETE", number, 163, 75);
}

void drawConnect(const ScreenState &s) {
  canvas.fillRoundRect(5, 26, 230, 88, 4, PANEL);
  canvas.setFont(&fonts::Font0);
  text("CONNECT TO WIFI", 13, 32, MUTED);
  canvas.setFont(&fonts::Font2);
  text("StickRide", 13, 43, WHITE);
  canvas.setFont(&fonts::Font0);
  text("PASSWORD", 13, 68, MUTED);
  canvas.setFont(&fonts::Font2);
  text(s.password, 13, 78, AQUA);
  canvas.setFont(&fonts::Font0);
  text("IMPORT / GPS", 139, 32, MUTED);
  text("192.168.4.1", 139, 49, WHITE);
  text("UDP : 10110", 139, 67, WHITE);
  text("(c) OpenMapTiles", 139, 87, MUTED);
  text("OpenStreetMap data", 139, 99, MUTED);
}
} // namespace

bool beginScreen() {
  M5.Display.setRotation(3);
  canvas.setColorDepth(16);
  return canvas.createSprite(240, 135) != nullptr;
}

void renderScreen(const ScreenState &s) {
  const char *section = s.page == 1   ? "RIDE"
                        : s.page == 2 ? "CONNECT"
                        : s.page == 3 ? "ROUTE"
                                      : "MAP";
  header(s, section);
  if (s.page == 1)
    drawData(s);
  else if (s.page == 2)
    drawConnect(s);
  else {
    drawMap(s);
    drawSidebar(s);
  }
  footer(s);
  canvas.pushSprite(0, 0);
}
