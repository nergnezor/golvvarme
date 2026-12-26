#pragma once
#include <WiFi.h>
#include "app.h"
#include "recovery.h"

namespace floorctrl {
static Recovery recovery;
static bool networkReady;

bool closeRecovery() {
  if (!recovery.active)
    return true;
  if (!WiFi.mode(WIFI_STA))
    return false;
  recovery.active = false;
  Serial.println("Reservnät stängt");
  return true;
}

bool openRecovery() {
  if (!networkReady || !storageOK || recovery.active)
    return false;
  const String key = prefs.getString("reserve", "");
  if (key.length() < 16 || key.length() > 63 || key == password ||
      key == prefs.getString("psk", ""))
    return false;
  if (!WiFi.softAP("Golvvarme-reserv", key.c_str(), 1, false, 1)) {
    WiFi.mode(WIFI_STA);
    return false;
  }
  IPAddress gateway(192, 168, 4, 1);
  if (!WiFi.softAPConfig(gateway, gateway, IPAddress(255, 255, 255, 0))) {
    WiFi.mode(WIFI_STA);
    return false;
  }
  recovery.active = true;
  recovery.opened = millis();
  Serial.print("Reservnät: http://");
  Serial.println(WiFi.softAPIP());
  return true;
}

bool setRecoveryKey(const String &key) {
  if (recovery.active || !storageOK || !networkReady || key.length() < 16 || key.length() > 63 ||
      key == password || key == prefs.getString("psk", ""))
    return false;
  for (size_t i = 0; i < key.length(); ++i)
    if (key[i] < 33 || key[i] > 126)
      return false;
  return prefs.putString("reserve", key);
}

void pollRecovery() {
  const uint32_t now = millis();
  if (recovery.expired(now))
    closeRecovery();
  if (recovery.button(now, digitalRead(0) == LOW)) {
    if (recovery.active)
      closeRecovery();
    else if (!openRecovery())
      Serial.println("Kontrollera reservnätets USB-inställningar");
  }
}
} // namespace floorctrl
