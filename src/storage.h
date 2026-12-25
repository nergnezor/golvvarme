#pragma once
#include <nvs.h>
#include "defaults.h"
#include "runtime.h"

namespace floorctrl {
class Storage {
  nvs_handle_t handle = 0;

public:
  bool begin() { return nvs_open("floor", NVS_READWRITE, &handle) == ESP_OK; }
  bool containsZones() {
    size_t n = 0;
    return nvs_get_blob(handle, "zones", nullptr, &n) != ESP_ERR_NVS_NOT_FOUND;
  }
  bool readZones(Settings &s) {
    size_t n = sizeof s;
    return nvs_get_blob(handle, "zones", &s, &n) == ESP_OK && n == sizeof s &&
           check(s, false, validId);
  }
  bool writeZones(const Settings &s) {
    return nvs_set_blob(handle, "zones", &s, sizeof s) == ESP_OK && nvs_commit(handle) == ESP_OK;
  }
  bool wasArmed() {
    uint8_t v = 0;
    return nvs_get_u8(handle, "armed", &v) == ESP_OK && v == 1;
  }
  bool persistArm(bool v) {
    return nvs_set_u8(handle, "armed", v) == ESP_OK && nvs_commit(handle) == ESP_OK;
  }
  String getString(const char *key, const char *fallback) {
    char buf[65];
    size_t n = sizeof buf;
    if (nvs_get_str(handle, key, buf, &n) != ESP_OK)
      return String(fallback);
    return String(buf);
  }
  bool putString(const char *key, const String &v) {
    return nvs_set_str(handle, key, v.c_str()) == ESP_OK && nvs_commit(handle) == ESP_OK;
  }
  bool wifi(const String &ssid, const String &psk, const String &admin) {
    return nvs_set_str(handle, "ssid", ssid.c_str()) == ESP_OK &&
           nvs_set_str(handle, "psk", psk.c_str()) == ESP_OK &&
           nvs_set_str(handle, "admin", admin.c_str()) == ESP_OK && nvs_commit(handle) == ESP_OK;
  }
};
} // namespace floorctrl
