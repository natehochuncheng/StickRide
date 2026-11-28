#pragma once
#include <Arduino.h>
#include <stdint.h>

struct RoadVertex {
  int32_t latMicro;
  int32_t lonMicro;
  uint8_t kind;
  bool startsWay;
};

// A compact, offline OpenStreetMap-derived extract. Coordinates are WGS84 microdegrees.
class RoadMap {
public:
  static constexpr size_t MAX_VERTICES = 12000;
  bool load();
  bool save(const String &body, String &error);
  bool installStaged(String &error);
  bool coversRegional(double lat, double lon) const;
  const RoadVertex *vertices() const {
    return vertices_;
  }
  size_t count() const {
    return count_;
  }
  bool covers(double lat, double lon) const;

private:
  RoadVertex *vertices_ = nullptr;
  bool regional_ = false;
  size_t count_ = 0;
  int32_t minLat_ = 0, maxLat_ = 0, minLon_ = 0, maxLon_ = 0;
  int32_t regionMinLat_ = 0, regionMaxLat_ = 0, regionMinLon_ = 0, regionMaxLon_ = 0;
};
