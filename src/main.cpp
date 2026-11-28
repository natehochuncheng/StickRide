#include "Navigation.h"
#include "Portal.h"
#include "RoadMap.h"
#include "Screen.h"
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
RoadMap roadMap;
bool canvasReady = false;
bool apReady = false;
bool simulation = false, fsReady = false;
bool navigationStarted = false;
int page = 0;
int zoom = 1;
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
  for (size_t i = 0; i < n; i++) {
    char line[48];
    const int length = snprintf(line, sizeof(line), "%.7f,%.7f\n", pending[i].lat, pending[i].lon);
    if (length <= 0 || length >= static_cast<int>(sizeof(line)) ||
        f.write(reinterpret_cast<const uint8_t *>(line), length) != static_cast<size_t>(length)) {
      ok = false;
      break;
    }
  }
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
  const bool live = gps.location.isValid() && gps.location.age() < 5000;
  const GeoPoint pos = simulation
                           ? (navigationStarted ? simPosition() : route[0])
                           : (live ? GeoPoint{gps.location.lat(), gps.location.lng()} : route[0]);
  const bool speedValid = gps.speed.isValid() && gps.speed.age() < 5000;
  ScreenState state{route,
                    count,
                    simulation,
                    live,
                    navigationStarted,
                    pos,
                    navigate(route, count, pos),
                    page,
                    zoom,
                    password,
                    speedValid,
                    speedValid ? gps.speed.kmph() : 0,
                    roadMap.vertices(),
                    roadMap.count(),
                    roadMap.covers(pos.lat, pos.lon),
                    roadMap.coversRegional(pos.lat, pos.lon)};
  renderScreen(state);
}
void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.BtnA.setHoldThresh(500);
  M5.BtnB.setHoldThresh(500);
  Serial.begin(115200);
  canvasReady = beginScreen();
  delay(500);
  memcpy(route, sample, sizeof(sample));
  count = sizeof(sample) / sizeof(sample[0]);
  WiFi.mode(WIFI_AP);
  Preferences prefs;
  prefs.begin("stickride", false);
  bool initialized = prefs.getBool("fs-init", false);
  String savedPassword = prefs.getString("ap-pass", "");
  if (savedPassword.length() == 8) {
    savedPassword.toCharArray(password, sizeof(password));
  } else {
    snprintf(password, sizeof(password), "%08lu", (unsigned long)(esp_random() % 100000000));
    prefs.putString("ap-pass", password);
  }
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
    if (!LittleFS.exists("/roads.txt") && LittleFS.exists("/roads.bak"))
      LittleFS.rename("/roads.bak", "/roads.txt");
    roadMap.load();
  }
  apReady = WiFi.softAP("StickRide", password);
  udp.begin(10110);
  server.on("/", HTTP_GET, [] { server.send_P(200, "text/html", PORTAL); });
  server.on("/route", HTTP_POST, uploadRoute);
  server.on("/map", HTTP_POST, [] {
    if (!fsReady) {
      server.send(503, "text/plain", "Storage unavailable");
      return;
    }
    String error;
    if (!roadMap.save(server.arg("plain"), error)) {
      server.send(400, "text/plain", error);
      return;
    }
    server.send(200, "text/plain", "Map saved: " + String(roadMap.count()) + " vertices.");
    Serial.printf("MAP vertices=%u\n", (unsigned)roadMap.count());
  });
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
    if (c == 'M') {
      uint32_t size = 0;
      if (Serial.readBytes(reinterpret_cast<char *>(&size), sizeof(size)) == sizeof(size) &&
          size <= 500000) {
        File file = LittleFS.open("/roads.tmp", "w");
        uint8_t buffer[256];
        uint32_t remaining = size;
        Serial.println("MAP_READY");
        while (file && remaining) {
          size_t want = min(static_cast<uint32_t>(sizeof(buffer)), remaining);
          size_t got = Serial.readBytes(reinterpret_cast<char *>(buffer), want);
          if (!got || file.write(buffer, got) != got)
            break;
          remaining -= got;
          Serial.write('K');
        }
        file.close();
        String error;
        if (!remaining && roadMap.installStaged(error))
          Serial.printf("MAP_OK %u\n", (unsigned)roadMap.count());
        else
          Serial.printf("MAP_FAIL %s\n", error.c_str());
      }
    }
    if (c == '?')
      Serial.printf("STATUS ap=%d fs=%d psram=%u sprite=%d points=%u roads=%u mode=%s nav=%d "
                    "gps=%d ip=%s pass=%s\n",
                    apReady, fsReady, ESP.getPsramSize(), canvasReady, (unsigned)count,
                    (unsigned)roadMap.count(), simulation ? "SIM" : "LIVE", navigationStarted,
                    gps.location.isValid() && gps.location.age() < 5000,
                    WiFi.softAPIP().toString().c_str(), password);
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
    navigationStarted = !navigationStarted;
    if (navigationStarted) {
      zoom = 2;
      page = 0;
    }
    simStart = millis();
    Serial.printf("NAV %s (front hold)\n", navigationStarted ? "STARTED" : "STOPPED");
    lastDraw = 0;
  }
  if (M5.BtnA.wasDoubleClicked()) {
    page = (page + 1) % 4;
    Serial.printf("PAGE %d (front double)\n", page);
    lastDraw = 0;
  } else if (M5.BtnA.wasSingleClicked()) {
    page = 0;
    zoom = (zoom + 1) % 4;
    Serial.printf("ZOOM %d\n", zoom + 1);
    lastDraw = 0;
  }
  if (M5.BtnB.wasSingleClicked()) {
    page = (page + 1) % 4;
    Serial.printf("PAGE %d (side)\n", page);
    lastDraw = 0;
  }
  if (M5.BtnB.wasHold()) {
    simulation = !simulation;
    navigationStarted = false;
    simStart = millis();
    Serial.printf("MODE %s (side hold)\n", simulation ? "SIMULATION" : "LIVE");
    lastDraw = 0;
  }
  if (canvasReady && millis() - lastDraw > 500) {
    draw();
    lastDraw = millis();
  }
  delay(5);
}
