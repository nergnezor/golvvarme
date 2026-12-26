#pragma once
#include <WiFi.h>
#include <esp_wifi.h>
#include "web.h"

#ifndef WITH_MATTER
#include "ota.h"
#endif
namespace floorctrl {
void startNetwork() {
  pinMode(0, INPUT_PULLUP);
  password = prefs.getString("admin", "");
  String ssid = prefs.getString("ssid", ""), psk = prefs.getString("psk", "");
  wifi_config_t profile = {};
  if (!ssid.length() || ssid.length() > sizeof profile.sta.ssid || psk.length() < 8 ||
      psk.length() >= sizeof profile.sta.password || password.length() < 16)
    return;
  memcpy(profile.sta.ssid, ssid.c_str(), ssid.length());
  memcpy(profile.sta.password, psk.c_str(), psk.length());
  WiFi.persistent(false);
  if (!WiFi.mode(WIFI_STA) || esp_wifi_set_config(WIFI_IF_STA, &profile) != ESP_OK)
    return;
  nonce = hexId(esp_random()) + hexId(esp_random()) + hexId(esp_random());
  networkReady = nonce.length() == 48;
  esp_wifi_connect();
}
void pollNetwork() {
  static uint32_t lastRetry;
  static bool servicesStarted;
  pollRecovery();
  pollTrial();
  if (!trial.testing && networkReady && WiFi.status() != WL_CONNECTED &&
      millis() - lastRetry >= 60000) {
    lastRetry = millis();
    esp_wifi_connect();
  }
  if (!trial.testing && networkReady && !servicesStarted && WiFi.status() == WL_CONNECTED) {
    servicesStarted = true;
    Serial.println(WiFi.localIP());
#ifdef WITH_MATTER
    startMatter();
#else
    MDNS.begin("golvvarme");
#endif
  }
  if (!online && networkReady && (recovery.active || WiFi.status() == WL_CONNECTED))
    startWeb();
  if (online)
    server.handleClient();
#ifdef WITH_MATTER
  static uint32_t last;
  if (millis() - last >= 3000) {
    last = millis();
    syncMatter();
  }
#else
  pollOta();
#endif
}
} // namespace floorctrl
