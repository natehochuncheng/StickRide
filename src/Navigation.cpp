#include "Navigation.h"
#include <algorithm>
#include <cmath>
static constexpr double R = 6371000.0, RAD = 3.14159265358979323846 / 180.0;
double distanceMeters(GeoPoint a, GeoPoint b) {
  double dy = (b.lat - a.lat) * RAD * R,
         dx = (b.lon - a.lon) * RAD * R * cos((a.lat + b.lat) * 0.5 * RAD);
  return hypot(dx, dy);
}
NavResult navigate(const GeoPoint *p, size_t n, GeoPoint pos) {
  NavResult out{0, 0, 0, 0};
  if (n < 2)
    return out;
  double total = 0, best = 1e100, bestAlong = 0, prefix = 0;
  for (size_t i = 0; i + 1 < n; ++i) {
    double c = cos((p[i].lat + p[i + 1].lat) * 0.5 * RAD);
    double x = (p[i + 1].lon - p[i].lon) * RAD * R * c, y = (p[i + 1].lat - p[i].lat) * RAD * R;
    double px = (pos.lon - p[i].lon) * RAD * R * c, py = (pos.lat - p[i].lat) * RAD * R;
    double len = hypot(x, y),
           t = len > 0 ? std::max(0.0, std::min(1.0, (px * x + py * y) / (len * len))) : 0;
    double d = hypot(px - t * x, py - t * y);
    if (d < best) {
      best = d;
      bestAlong = prefix + t * len;
      out.segment = i;
    }
    prefix += len;
    total += len;
  }
  out.offRoute = best;
  out.remaining = std::max(0.0, total - bestAlong);
  out.fraction = total > 0 ? bestAlong / total : 0;
  return out;
}
