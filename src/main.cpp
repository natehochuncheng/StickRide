#include "Navigation.h"
#include "Portal.h"
#include <LittleFS.h>
#include <M5Unified.h>
#include <Preferences.h>
#include <TinyGPS++.h>
#include <WebServer.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <math.h>

static constexpr size_t MAX_POINTS = 1000;
GeoPoint route[MAX_POINTS], pending[MAX_POINTS];
size_t count = 0;
const GeoPoint sample[] = {{51.50000, -0.12000}, {51.50060, -0.11960}, {51.50100, -0.11850},
                           {51.50180, -0.11880}, {51.50210, -0.11740}, {51.50300, -0.11700}};
WebServer server(80);
WiFiUDP udp;
TinyGPSPlus gps;
M5Canvas canvas(&M5.Display);
bool canvasReady = false;
bool apReady = false;
bool simulation = true, fsReady = false;
bool frontHeld = false;
int page = 0;
unsigned long lastDraw = 0, simStart = 0;
char password[12];

bool parseLine(const String &line, GeoPoint &p) {
  char extra;
  double lat, lon;
  if (sscanf(line.c_str(), " %lf , %lf %c", &lat, &lon, &extra) != 2 || !isfinite(lat) ||
      !isfinite(lon) || fabs(lat) > 90 || fabs(lon) > 180)
    return false;
  p = {lat, lon};
  return true;
}
bool loadRoute() {
  File f = LittleFS.open("/route.csv", "r");
  if (!f)
    return false;
  size_t n = 0;
  while (f.available()) {
    String s = f.readStringUntil('\n');
    s.trim();
    if (!s.length())
      continue;
    if (n >= MAX_POINTS || !parseLine(s, pending[n])) {
      f.close();
      return false;
    }
    n++;
  }
  f.close();
  if (n < 2)
    return false;
  memcpy(route, pending, n * sizeof(GeoPoint));
  count = n;
  return true;
}
void uploadRoute() {
  if (!fsReady) {
    server.send(503, "text/plain", "Storage unavailable");
    return;
  }
  String body = server.arg("plain");
  if (body.length() > 30000) {
    server.send(413, "text/plain", "Route too large");
    return;
  }
  size_t n = 0;
  int start = 0;
  while (start < (int)body.length()) {
    int end = body.indexOf('\n', start);
    if (end < 0)
      end = body.length();
    String s = body.substring(start, end);
    s.trim();
    if (s.length() && (n >= MAX_POINTS || !parseLine(s, pending[n++]))) {
      server.send(400, "text/plain", "Invalid coordinates or too many points");
      return;
    }
    start = end + 1;
  }
  if (n < 2) {
    server.send(400, "text/plain", "At least two points required");
    return;
  }
  File f = LittleFS.open("/route.tmp", "w");
  if (!f) {
    server.send(500, "text/plain", "Cannot write route");
    return;
  }
  bool ok = true;
  for (size_t i = 0; i < n; i++)
    if (f.printf("%.7f,%.7f\n", pending[i].lat, pending[i].lon) == 0)
      ok = false;
  f.close();
  if (!ok) {
    LittleFS.remove("/route.tmp");
    server.send(500, "text/plain", "Storage write failed");
    return;
  }
  LittleFS.remove("/route.bak");
  bool had = LittleFS.exists("/route.csv");
  if (had && !LittleFS.rename("/route.csv", "/route.bak")) {
    server.send(500, "text/plain", "Cannot back up route");
    return;
  }
  if (!LittleFS.rename("/route.tmp", "/route.csv")) {
    if (had)
      LittleFS.rename("/route.bak", "/route.csv");
    server.send(500, "text/plain", "Cannot save route");
    return;
  }
  LittleFS.remove("/route.bak");
  memcpy(route, pending, n * sizeof(GeoPoint));
  count = n;
  simStart = millis();
  server.send(200, "text/plain", "Route saved: " + String(n) + " points.");
  Serial.printf("ROUTE points=%u\n", (unsigned)n);
}
GeoPoint simPosition() {
  double total = 0;
  for (size_t i = 1; i < count; i++)
    total += distanceMeters(route[i - 1], route[i]);
  double at = fmod((millis() - simStart) * 0.004, total > 1 ? total : 1);
  for (size_t i = 1; i < count; i++) {
    double d = distanceMeters(route[i - 1], route[i]);
    if (at <= d && d > 0) {
      double t = at / d;
      return {route[i - 1].lat + (route[i].lat - route[i - 1].lat) * t,
              route[i - 1].lon + (route[i].lon - route[i - 1].lon) * t};
    }
    at -= d;
  }
  return route[0];
}
void draw() {
  auto &d = canvas;
  d.fillScreen(0x08A3);
  d.fillRect(0, 0, 240, 18, 0x11E8);
  d.setTextSize(1);
  d.setTextColor(TFT_WHITE, 0x11E8);
  bool live = gps.location.isValid() && gps.location.age() < 5000;
  GeoPoint pos = simulation ? simPosition()
                            : (live ? GeoPoint{gps.location.lat(), gps.location.lng()} : route[0]);
  NavResult nav = navigate(route, count, pos);
  d.setCursor(7, 5);
  d.printf("STICKRIDE   %s", simulation ? "SIMULATION" : (live ? "GPS LIVE" : "GPS WAIT/STALE"));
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
    if (simulation || live) {
      if (simulation)
        d.printf("%.1f km/h", 14.4);
      else if (gps.speed.isValid() && gps.speed.age() < 5000)
        d.printf("%.1f km/h", gps.speed.kmph());
      else
        d.print("-- km/h");
      d.printf("\n\n%.2f km left\n\n%.0f%%  %s", nav.remaining / 1000, nav.fraction * 100,
               nav.offRoute > 50 ? "OFF" : "ON");
    } else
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
  if (simulation || live)
    d.fillCircle(X(pos), Y(pos), 5, TFT_BLACK);
  if (simulation || live)
    d.fillCircle(X(pos), Y(pos), 3, TFT_YELLOW);
  d.clearClipRect();
  d.fillRect(0, 116, 240, 19, 0x11E8);
  d.setTextColor(TFT_WHITE, 0x11E8);
  d.setCursor(7, 121);
  if (simulation || live)
    d.printf("%.2fkm  %.0f%% %s", nav.remaining / 1000, nav.fraction * 100,
             nav.offRoute > 50 ? "OFF ROUTE" : "");
  else
    d.print("A: page  B: simulation/live");
  canvas.pushSprite(0, 0);
}
void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.BtnA.setHoldThresh(1000);
  Serial.begin(115200);
  M5.Display.setRotation(3);
  canvas.setColorDepth(16);
  canvasReady = canvas.createSprite(240, 135) != nullptr;
  delay(500);
  memcpy(route, sample, sizeof(sample));
  count = sizeof(sample) / sizeof(sample[0]);
  Preferences prefs;
  prefs.begin("stickride", false);
  bool initialized = prefs.getBool("fs-init", false);
  fsReady = LittleFS.begin(false);
  if (!fsReady && !initialized) {
    fsReady = LittleFS.format() && LittleFS.begin(false);
  }
  if (fsReady && !initialized)
    prefs.putBool("fs-init", true);
  prefs.end();
  if (fsReady) {
    if (!LittleFS.exists("/route.csv") && LittleFS.exists("/route.bak"))
      LittleFS.rename("/route.bak", "/route.csv");
    loadRoute();
  }
  snprintf(password, sizeof(password), "%08lu", (unsigned long)(esp_random() % 100000000));
  WiFi.mode(WIFI_AP);
  apReady = WiFi.softAP("StickRide", password);
  udp.begin(10110);
  server.on("/", HTTP_GET, [] { server.send_P(200, "text/html", PORTAL); });
  server.on("/route", HTTP_POST, uploadRoute);
  server.begin();
  simStart = millis();
  Serial.printf("READY board=%d display=%dx%d ap=%d fs=%d ip=%s pass=%s points=%u\n",
                (int)M5.getBoard(), M5.Display.width(), M5.Display.height(), apReady, fsReady,
                WiFi.softAPIP().toString().c_str(), password, (unsigned)count);
  Serial.printf("HEALTH psram=%u sprite=%d\n", ESP.getPsramSize(), canvasReady);
}
void loop() {
  M5.update();
  if (Serial.available()) {
    char c = Serial.read();
    if (c == '?')
      Serial.printf(
          "STATUS ap=%d fs=%d psram=%u sprite=%d points=%u mode=%s gps=%d ip=%s pass=%s\n", apReady,
          fsReady, ESP.getPsramSize(), canvasReady, (unsigned)count, simulation ? "SIM" : "LIVE",
          gps.location.isValid() && gps.location.age() < 5000, WiFi.softAPIP().toString().c_str(),
          password);
  }
  server.handleClient();
  int n = udp.parsePacket();
  if (n > 0) {
    while (udp.available())
      gps.encode((char)udp.read());
    if (gps.location.isUpdated())
      Serial.println("GPS valid update");
  }
  if (M5.BtnA.wasHold()) {
    frontHeld = true;
    simulation = !simulation;
    simStart = millis();
    Serial.printf("MODE %s (front hold)\n", simulation ? "SIMULATION" : "LIVE");
    lastDraw = 0;
  }
  if (M5.BtnA.wasReleased()) {
    if (!frontHeld) {
      page = (page + 1) % 4;
      Serial.printf("PAGE %d\n", page);
      lastDraw = 0;
    }
    frontHeld = false;
  }
  if (M5.BtnB.wasPressed()) {
    simulation = !simulation;
    simStart = millis();
    Serial.printf("MODE %s (side)\n", simulation ? "SIMULATION" : "LIVE");
    lastDraw = 0;
  }
  if (canvasReady && millis() - lastDraw > 500) {
    draw();
    lastDraw = millis();
  }
  delay(5);
}
