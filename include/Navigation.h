#pragma once
#include <stddef.h>
struct GeoPoint {
  double lat, lon;
};
struct NavResult {
  double offRoute, remaining, fraction;
  size_t segment;
};
double distanceMeters(GeoPoint a, GeoPoint b);
NavResult navigate(const GeoPoint *points, size_t count, GeoPoint position);
