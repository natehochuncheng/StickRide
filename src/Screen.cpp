#include "Screen.h"
#include <M5Unified.h>
#include <math.h>

namespace {
M5Canvas canvas(&M5.Display);
}

bool beginScreen() {
  M5.Display.setRotation(3);
  canvas.setColorDepth(16);
  return canvas.createSprite(240, 135) != nullptr;
}

void renderScreen(const ScreenState &state) {
  const auto *route = state.route;
  const size_t count = state.count;
  const bool simulation = state.simulation;
  const bool live = state.live;
  const bool started = state.started;
  const GeoPoint pos = state.position;
  const NavResult nav = state.navigation;
  const int page = state.page;
  const char *password = state.password;
  auto &d = canvas;
  d.fillScreen(0x08A3);
  d.fillRect(0, 0, 240, 18, 0x11E8);
  d.setTextSize(1);
  d.setTextColor(TFT_WHITE, 0x11E8);
  d.setCursor(7, 5);
  d.printf("STICKRIDE   %s",
           simulation ? "SIMULATION" : (live ? (started ? "NAV GPS" : "READY GPS") : "GPS WAIT"));
  if (page == 2) {
    d.setTextColor(TFT_WHITE, 0x08A3);
    d.setCursor(8, 25);
    d.printf("WiFi: StickRide\n\nPassword: %s\n\nOpen 192.168.4.1\n\nGPS: UDP port 10110",
             password);
    canvas.pushSprite(0, 0);
    return;
  }
  if (page == 1) {
    d.setTextColor(TFT_WHITE, 0x08A3);
    d.setTextSize(2);
    d.setCursor(8, 25);
    if ((simulation || live) && started) {
      if (simulation)
        d.printf("%.1f km/h", 14.4);
      else if (state.speedValid)
        d.printf("%.1f km/h", state.speedKmph);
      else
        d.print("-- km/h");
      d.printf("\n\n%.2f km left\n\n%.0f%%  %s", nav.remaining / 1000, nav.fraction * 100,
               nav.offRoute > 50 ? "OFF" : "ON");
    } else if (!started)
      d.print("Hold A to start");
    else
      d.print("Waiting for GPS");
    canvas.pushSprite(0, 0);
    return;
  }
  double minLat = route[0].lat, maxLat = minLat, minLon = route[0].lon, maxLon = minLon;
  for (size_t i = 1; i < count; i++) {
    minLat = min(minLat, route[i].lat);
    maxLat = max(maxLat, route[i].lat);
    minLon = min(minLon, route[i].lon);
    maxLon = max(maxLon, route[i].lon);
  }
  if (page == 0 && (simulation || live)) {
    double spanLat = max(maxLat - minLat, 0.001), spanLon = max(maxLon - minLon, 0.001);
    minLat = pos.lat - spanLat * 0.30;
    maxLat = pos.lat + spanLat * 0.30;
    minLon = pos.lon - spanLon * 0.30;
    maxLon = pos.lon + spanLon * 0.30;
  }
  double latSpan = max(maxLat - minLat, 0.00001), lonSpan = max(maxLon - minLon, 0.00001),
         c = cos((minLat + maxLat) * 0.5 * 3.141592653589793 / 180);
  double scale = min(220.0 / (lonSpan * max(c, 0.01)), 91.0 / latSpan);
  double midlat = (minLat + maxLat) / 2, midlon = (minLon + maxLon) / 2;
  auto X = [&](GeoPoint p) { return (int)(120 + (p.lon - midlon) * c * scale); };
  auto Y = [&](GeoPoint p) { return (int)(67 - (p.lat - midlat) * scale); };
  d.setClipRect(0, 19, 240, 94);
  for (size_t i = 1; i < count; i++) {
    d.drawLine(X(route[i - 1]), Y(route[i - 1]) + 1, X(route[i]), Y(route[i]) + 1, 0x0330);
    d.drawLine(X(route[i - 1]), Y(route[i - 1]), X(route[i]), Y(route[i]), TFT_CYAN);
  }
  d.fillCircle(X(pos), Y(pos), 5, TFT_BLACK);
  d.fillCircle(X(pos), Y(pos), 3, (simulation || live) ? TFT_YELLOW : TFT_LIGHTGREY);
  d.clearClipRect();
  d.fillRect(0, 116, 240, 19, 0x11E8);
  d.setTextColor(TFT_WHITE, 0x11E8);
  d.setCursor(7, 121);
  if (!started)
    d.print("HOLD A: START NAV");
  else if (simulation || live)
    d.printf("%.2fkm  %.0f%% %s", nav.remaining / 1000, nav.fraction * 100,
             nav.offRoute > 50 ? "OFF ROUTE" : "");
  else
    d.print("WAITING FOR GPS FIX");
  canvas.pushSprite(0, 0);
}
