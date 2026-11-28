#include "Navigation.h"
#include <cassert>
#include <cmath>
#include <cstdio>
int main() {
  GeoPoint line[] = {{0, 0}, {0, 0.001}, {0, 0.002}};
  auto mid = navigate(line, 3, {0.0001, 0.0005});
  assert(std::abs(mid.offRoute - 11.12) < 0.2);
  assert(std::abs(mid.remaining - 166.8) < 1);
  assert(std::abs(mid.fraction - 0.25) < 0.001);
  auto before = navigate(line, 3, {0, -0.001});
  assert(before.fraction == 0);
  auto end = navigate(line, 3, {0, 0.003});
  assert(end.remaining < 0.01);
  GeoPoint duplicate[] = {{0, 0}, {0, 0}, {0, 0.001}};
  assert(std::isfinite(navigate(duplicate, 3, {0, 0}).fraction));
  assert(navigate(line, 1, {0, 0}).remaining == 0);
  puts("navigation tests passed");
}
