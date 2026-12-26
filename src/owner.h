#pragma once
#include <WebServer.h>
#include <ArduinoJson.h>
#include <esp_wifi.h>
#include "access_point.h"
#include "owner_page.h"

namespace floorctrl {
static WebServer server(80);

// Restrict recovery to the physical AP interface and its one associated station.
// No redirects, CORS or credentials from the previous owner are required.
bool fromReserve() {
  if (!recovery.active || !server.client() || server.client().localIP() != WiFi.softAPIP())
    return false;
  if (WiFi.softAPgetStationNum() != 1)
    return false;
  auto remote = server.client().remoteIP();
  auto ap = WiFi.softAPIP();
  auto lan = WiFi.localIP();
  bool sameLan = true;
  for (unsigned i = 0; i < 3; i++) {
    if (remote[i] != ap[i])
      return false;
    if (lan[i] != ap[i])
      sameLan = false;
  }
  if (sameLan)
    return false;
  const String host = ap.toString();
  return server.hostHeader() == host || server.hostHeader() == host + ":80";
}

bool connectProfile(const String &ssid, const String &psk) {
  wifi_config_t profile = {};
  if (!ssid.length() || ssid.length() > sizeof profile.sta.ssid || psk.length() < 8 ||
      psk.length() >= sizeof profile.sta.password)
    return false;
  memcpy(profile.sta.ssid, ssid.c_str(), ssid.length());
  memcpy(profile.sta.password, psk.c_str(), psk.length());
  esp_wifi_disconnect();
  return esp_wifi_set_config(WIFI_IF_STA, &profile) == ESP_OK && esp_wifi_connect() == ESP_OK;
}

struct Trial {
  String ssid, psk, admin;
  uint32_t since = 0;
  bool testing = false, saved = false, error = false, started = false;
};
static Trial trial;

void finishTrial(bool success) {
  if (success)
    success = prefs.wifi(trial.ssid, trial.psk, trial.admin);
  if (success) {
    password = trial.admin;
    nonce = hexId(esp_random()) + hexId(esp_random()) + hexId(esp_random());
  } else {
    connectProfile(prefs.getString("ssid", ""), prefs.getString("psk", ""));
  }
  trial = Trial{};
  trial.saved = success;
  trial.error = !success;
}
void pollTrial() {
  if (!trial.testing) {
    if (!recovery.active && (trial.saved || trial.error))
      trial = Trial{};
    return;
  }
  uint32_t elapsed = millis() - trial.since;
  if (!recovery.active || elapsed >= 60000) {
    finishTrial(false);
    return;
  }
  if (!trial.started) {
    if (elapsed < 900)
      return;
    trial.started = true;
    if (!connectProfile(trial.ssid, trial.psk))
      finishTrial(false);
    return;
  }
  if (elapsed > 3000 && WiFi.status() == WL_CONNECTED && WiFi.SSID() == trial.ssid &&
      uint32_t(WiFi.localIP()) != 0)
    finishTrial(true);
}
void installRoutes() {
  server.on("/install", HTTP_GET, [] {
    if (!fromReserve()) {
      server.send(404);
      return;
    }
    server.sendHeader("Cache-Control", "no-store");
    server.sendHeader("X-Frame-Options", "DENY");
    server.send_P(200, "text/html; charset=utf-8", ownerPage);
  });
  server.on("/install/status", HTTP_GET, [] {
    if (!fromReserve()) {
      server.send(404);
      return;
    }
    JsonDocument d;
    d["saved"] = trial.saved;
    d["testing"] = trial.testing;
    d["error"] = trial.error;
    if (trial.saved)
      d["ip"] = WiFi.localIP().toString();
    String body;
    serializeJson(d, body);
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", body);
  });
  server.on("/install", HTTP_POST, [] {
    if (!fromReserve() || server.header("X-Control") != "install") {
      server.send(403);
      return;
    }
    if (trial.testing || !storageOK || millis() - recovery.opened > Recovery::windowMs - 65000) {
      server.send(409);
      return;
    }
    JsonDocument d;
    if (server.arg("plain").length() > 512 || deserializeJson(d, server.arg("plain"))) {
      server.send(400);
      return;
    }
    String ssid = d["ssid"] | "", psk = d["psk"] | "", admin = d["admin"] | "";
    if (!ssid.length() || ssid.length() > 32 || psk.length() < 8 || psk.length() > 63 ||
        admin.length() < 16 || admin.length() > 64 || admin == psk || admin == password ||
        admin == prefs.getString("reserve", "") || psk == prefs.getString("reserve", "")) {
      server.send(400);
      return;
    }
    trial = Trial{};
    trial.ssid = ssid;
    trial.psk = psk;
    trial.admin = admin;
    trial.since = millis();
    trial.testing = true;
    server.send(202, "text/plain", "OK");
  });
}
} // namespace floorctrl
