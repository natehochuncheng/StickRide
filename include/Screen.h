#pragma once
#include "Navigation.h"
#include "RoadMap.h"

struct ScreenState {
  const GeoPoint *route;
  size_t count;
  bool simulation;
  bool live;
  bool started;
  GeoPoint position;
  NavResult navigation;
  int page;
  int zoom;
  const char *password;
  bool speedValid;
  double speedKmph;
  const RoadVertex *roads;
  size_t roadCount;
  bool mapCoversPosition;
  bool regionalMap;
};

bool beginScreen();
void renderScreen(const ScreenState &state);
