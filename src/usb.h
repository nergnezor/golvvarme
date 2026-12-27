#pragma once
#include "web.h"

#ifndef WITH_MATTER
#include "ota.h"
#endif
namespace floorctrl {
static String line;
bool usbCommand(JsonDocument &d) {
  String cmd = d["cmd"] | "";
  if (cmd == "status") {
    Serial.println(statusJSON());
    return true;
  }
  if (cmd == "stop") {
    runtime.stop();
    bool ok = prefs.persistArm(false);
    if (!ok)
      storageOK = false;
    return ok;
  }
  if (cmd != "wifi") return false;
  if (cmd == "zone")
    return change(d, true);
#ifdef WITH_MATTER
  if (cmd == "pair" && matterReady && !Matter.isDeviceCommissioned()) {
    Serial.println(Matter.getManualPairingCode());
    return true;
  }
#else
  if (cmd == "ota")
    return startOta();
  if (ota)
    return false;
#endif
  if (runtime.snapshot().armed || !storageOK)
    return false;
  if (cmd == "demo" && d["enabled"].is<bool>()) {
    const bool enable = d["enabled"];
    if (!prefs.putString("demo", enable ? "1" : "0"))
      return false;
    demoRequested = enable;
    return true;
  }
  if (cmd == "name" && d["zone"].is<unsigned>()) {
    unsigned i = d["zone"].as<unsigned>() - 1;
    String label = d["name"] | "";
    if (i >= N || !label.length() || label.length() > 40)
      return false;
    String key = String("name") + i;
    if (!prefs.putString(key.c_str(), label))
      return false;
    labels[i] = label;
    return true;
  }
  if (cmd == "wifi") {
    String ssid = d["ssid"] | "", psk = d["psk"] | "", key = d["admin"] | "";
    if (!ssid.length() || ssid.length() > 32 || psk.length() < 8 || psk.length() > 63 ||
        key.length() < 16 || key.length() > 64)
      return false;
    if (!prefs.wifi(ssid, psk, key))
      return false;
    ESP.restart();
  }
  if (cmd == "pump" && d["managed"].is<bool>() && d["seconds"].is<unsigned>()) {
    Settings next = cfg;
    next.managed = d["managed"].as<bool>();
    next.seconds = d["seconds"].as<unsigned>();
    return save(next);
  }
  if (cmd == "arm" && d["confirm"] == "ACTIVE_LOW_VERIFIED" && check(cfg, true, validId)) {
    if (!runtime.snapshot().ready(clockMs()) || !prefs.writeZones(cfg) || !runtime.arm())
      return false;
    if (!prefs.persistArm(true)) {
      runtime.stop();
      storageOK = false;
      return false;
    }
    return true;
  }
  return false;
}
void usb() {
  static bool overflow;
  for (unsigned k = 0; k < 128 && Serial.available(); k++) {
    char c = Serial.read();
    if (c == '\n') {
      JsonDocument d;
      bool ok = !overflow && !deserializeJson(d, line) && usbCommand(d);
      Serial.println(ok ? "OK" : "FEL");
      line = "";
      overflow = false;
    } else if (line.length() < 512)
      line += c;
    else
      overflow = true;
  }
}
} // namespace floorctrl
