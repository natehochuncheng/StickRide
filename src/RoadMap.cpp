#include "RoadMap.h"
#include <LittleFS.h>
#include <esp_heap_caps.h>
#include <limits.h>

namespace {
bool parseVertex(const String &line, RoadVertex &out) {
  long lat, lon;
  unsigned kind, start;
  char extra;
  if (sscanf(line.c_str(), " %ld , %ld , %u , %u %c", &lat, &lon, &kind, &start, &extra) != 4 ||
      lat < -90000000L || lat > 90000000L || lon < -180000000L || lon > 180000000L || kind < 1 ||
      kind > 4 || start > 1)
    return false;
  out = {static_cast<int32_t>(lat), static_cast<int32_t>(lon), static_cast<uint8_t>(kind),
         start != 0};
  return true;
}
} // namespace

bool RoadMap::load() {
  if (!vertices_)
    vertices_ = static_cast<RoadVertex *>(
        heap_caps_malloc(MAX_VERTICES * sizeof(RoadVertex), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  if (!vertices_)
    return false;
  File file = LittleFS.open("/roads.txt", "r");
  if (!file)
    return false;
  size_t n = 0;
  bool regional = false;
  int32_t minLat = INT32_MAX, maxLat = INT32_MIN, minLon = INT32_MAX, maxLon = INT32_MIN;
  int32_t rMinLat = INT32_MAX, rMaxLat = INT32_MIN, rMinLon = INT32_MAX, rMaxLon = INT32_MIN;
  while (file.available()) {
    String line = file.readStringUntil('\n');
    line.trim();
    if (!line.length())
      continue;
    if (n >= MAX_VERTICES || !parseVertex(line, vertices_[n]) ||
        (n == 0 && !vertices_[n].startsWay)) {
      count_ = 0;
      return false;
    }
    const auto &v = vertices_[n++];
    if (v.kind == 4) {
      regional = true;
      rMinLat = min(rMinLat, v.latMicro);
      rMaxLat = max(rMaxLat, v.latMicro);
      rMinLon = min(rMinLon, v.lonMicro);
      rMaxLon = max(rMaxLon, v.lonMicro);
    } else {
      minLat = min(minLat, v.latMicro);
      maxLat = max(maxLat, v.latMicro);
      minLon = min(minLon, v.lonMicro);
      maxLon = max(maxLon, v.lonMicro);
    }
  }
  if (n < 2) {
    count_ = 0;
    return false;
  }
  count_ = n;
  regional_ = regional;
  regionMinLat_ = rMinLat;
  regionMaxLat_ = rMaxLat;
  regionMinLon_ = rMinLon;
  regionMaxLon_ = rMaxLon;
  minLat_ = minLat;
  maxLat_ = maxLat;
  minLon_ = minLon;
  maxLon_ = maxLon;
  return true;
}

bool RoadMap::covers(double lat, double lon) const {
  return count_ && lat * 1e6 >= minLat_ && lat * 1e6 <= maxLat_ && lon * 1e6 >= minLon_ &&
         lon * 1e6 <= maxLon_;
}

bool RoadMap::coversRegional(double lat, double lon) const {
  return regional_ && count_ && lat * 1e6 >= regionMinLat_ && lat * 1e6 <= regionMaxLat_ &&
         lon * 1e6 >= regionMinLon_ && lon * 1e6 <= regionMaxLon_;
}

bool RoadMap::save(const String &body, String &error) {
  if (body.length() > 100000) {
    error = "Map exceeds 100 KB";
    return false;
  }
  size_t n = 0;
  int start = 0;
  while (start < static_cast<int>(body.length())) {
    int end = body.indexOf('\n', start);
    if (end < 0)
      end = body.length();
    String line = body.substring(start, end);
    line.trim();
    if (line.length()) {
      RoadVertex vertex;
      if (n >= MAX_VERTICES || !parseVertex(line, vertex) || (n == 0 && !vertex.startsWay)) {
        error = "Invalid map or too many vertices";
        return false;
      }
      ++n;
    }
    start = end + 1;
  }
  if (n < 2) {
    error = "Map needs at least two vertices";
    return false;
  }
  File file = LittleFS.open("/roads.tmp", "w");
  if (!file) {
    error = "Cannot write map";
    return false;
  }
  bool ok =
      file.write(reinterpret_cast<const uint8_t *>(body.c_str()), body.length()) == body.length();
  file.close();
  if (!ok) {
    LittleFS.remove("/roads.tmp");
    error = "Map write failed";
    return false;
  }
  return installStaged(error);
}

bool RoadMap::installStaged(String &error) {
  File staged = LittleFS.open("/roads.tmp", "r");
  if (!staged) {
    error = "No staged map";
    return false;
  }
  size_t n = 0;
  while (staged.available()) {
    String line = staged.readStringUntil('\n');
    line.trim();
    if (!line.length())
      continue;
    RoadVertex vertex;
    if (n >= MAX_VERTICES || !parseVertex(line, vertex) || (n == 0 && !vertex.startsWay)) {
      error = "Invalid map or too many vertices";
      return false;
    }
    ++n;
  }
  staged.close();
  if (n < 2) {
    error = "Map needs at least two vertices";
    return false;
  }
  if (LittleFS.exists("/roads.bak"))
    LittleFS.remove("/roads.bak");
  bool had = LittleFS.exists("/roads.txt");
  if (had && !LittleFS.rename("/roads.txt", "/roads.bak")) {
    error = "Cannot back up map";
    return false;
  }
  if (!LittleFS.rename("/roads.tmp", "/roads.txt")) {
    if (had)
      LittleFS.rename("/roads.bak", "/roads.txt");
    error = "Cannot save map";
    return false;
  }
  if (!load()) {
    LittleFS.remove("/roads.txt");
    if (had) {
      LittleFS.rename("/roads.bak", "/roads.txt");
      load();
    }
    error = "Cannot load saved map";
    return false;
  }
  if (had)
    LittleFS.remove("/roads.bak");
  return true;
}
