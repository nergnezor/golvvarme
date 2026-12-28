#pragma once
#include "app.h"
#include "plan.h"
#include <ArduinoJson.h>
#include <WebServer.h>

namespace floorctrl {
static Layout layout = initialLayout;
static portMUX_TYPE layoutLock = portMUX_INITIALIZER_UNLOCKED;

inline Layout currentLayout() {
  portENTER_CRITICAL(&layoutLock);
  const Layout copy = layout;
  portEXIT_CRITICAL(&layoutLock);
  return copy;
}

bool applyLayout(const String &body, bool persist) {
  JsonDocument doc;
  if (body.length() > 160 || deserializeJson(doc, body) || !doc.is<JsonArray>() || doc.size() != N)
    return false;
  Layout next{};
  for (unsigned i = 0; i < N; ++i) {
    auto point = doc[i].as<JsonArray>();
    if (point.size() != 2 || !point[0].is<int>() || !point[1].is<int>())
      return false;
    next.zones[i] = {point[0].as<int>(), point[1].as<int>()};
  }
  if (!next.valid())
    return false;
  if (persist) {
    String compact;
    serializeJson(doc, compact);
    if (!storageOK || !prefs.putString("oledPlan", compact))
      return false;
  }
  portENTER_CRITICAL(&layoutLock);
  layout = next;
  portEXIT_CRITICAL(&layoutLock);
  return true;
}

String planJSON() {
  JsonDocument doc;
  for (const auto &room : rooms) {
    auto bounds = doc["rooms"].add<JsonArray>();
    bounds.add(room.left);
    bounds.add(room.top);
    bounds.add(room.right);
    bounds.add(room.bottom);
  }
  for (const auto &w : walls) {
    auto wall = doc["walls"].add<JsonArray>();
    wall.add(w.x1);
    wall.add(w.y1);
    wall.add(w.x2);
    wall.add(w.y2);
  }
  const auto copy = currentLayout();
  for (const auto &p : copy.zones) {
    auto point = doc["zones"].add<JsonArray>();
    point.add(p.x);
    point.add(p.y);
  }
  String result;
  serializeJson(doc, result);
  return result;
}
} // namespace floorctrl
