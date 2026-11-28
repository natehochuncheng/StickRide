#pragma once
#include "Navigation.h"

struct ScreenState {
  const GeoPoint *route;
  size_t count;
  bool simulation;
  bool live;
  bool started;
  GeoPoint position;
  NavResult navigation;
  int page;
  const char *password;
  bool speedValid;
  double speedKmph;
};

bool beginScreen();
void renderScreen(const ScreenState &state);
