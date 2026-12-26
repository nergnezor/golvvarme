#pragma once
#include "owner.h"
#include <ArduinoOTA.h>
#include <ESPmDNS.h>

namespace floorctrl {
bool ota;
uint32_t otaStart;

bool startOta() {
  if (!online || ota || trial.testing || (WiFi.status() != WL_CONNECTED && !recovery.active) ||
      runtime.snapshot().armed)
    return false;
  ArduinoOTA.setPassword(password.c_str());
  ArduinoOTA.begin();
  otaStart = millis();
  ota = true;
  return true;
}
void pollOta() {
  if (ota) {
    if (millis() - otaStart >= 180000) {
      ArduinoOTA.end();
      ota = false;
    } else
      ArduinoOTA.handle();
  }
}
} // namespace floorctrl
