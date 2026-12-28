#pragma once
#include <Arduino.h>
#include <atomic>
#include "storage.h"
#include "demo.h"

namespace floorctrl {
// Foreground state is owned by the Arduino loop. Runtime is the only bridge
// to the control task. Never block that task on Wi-Fi, serialization or NVS.
static Storage prefs;
static Runtime runtime;
static Settings cfg;
static String labels[N], password, nonce;
static bool storageOK, online;
static std::atomic<bool> demoRequested{false};
#ifdef WITH_OLED
static portMUX_TYPE mirrorLock = portMUX_INITIALIZER_UNLOCKED;
static float weekData[N][64];
static uint8_t mirror[1024];
static uint32_t mirrorTime;
static bool mirrorOK;
static std::atomic<unsigned> displayFrames{0}, displayLate{0}, displayErrors{0};
static std::atomic<int> displayContrast{-1};
#endif
inline float demoHour() { return esp_timer_get_time() / 3600000000.0f; }

String hexId(uint64_t id) {
  char b[17];
  snprintf(b, sizeof b, "%016llX", (unsigned long long)id);
  return String(b);
}

bool save(const Settings &next) {
  if (!storageOK || !check(next, false, validId))
    return false;
  if (!prefs.writeZones(next)) {
    runtime.stop();
    storageOK = false;
    return false;
  }
  cfg = next;
  runtime.configure(cfg);
  return true;
}
void loadSettings() {
  storageOK = prefs.begin();
  demoRequested = storageOK && prefs.getString("demo", "0") == "1";
  for (unsigned i = 0; i < N; i++) {
    String key = String("name") + i;
    labels[i] = prefs.getString(key.c_str(), defaults[i].name);
    cfg.target[i] = defaults[i].target;
    cfg.offset[i] = defaults[i].offset;
    cfg.rom[i] = defaults[i].rom;
    cfg.enabled[i] = true;
  }
  if (storageOK && prefs.containsZones()) {
    Settings saved;
    if (prefs.readZones(saved))
      cfg = saved;
    else
      storageOK = false;
  }
  if (!check(cfg, false, validId))
    storageOK = false;
  bool resume = storageOK && check(cfg, true, validId) && prefs.wasArmed();
  esp_reset_reason_t reset = esp_reset_reason();
  if (reset == ESP_RST_PANIC || reset == ESP_RST_INT_WDT || reset == ESP_RST_TASK_WDT ||
      reset == ESP_RST_WDT || reset == ESP_RST_BROWNOUT) {
    resume = false;
    if (storageOK && prefs.wasArmed() && !prefs.persistArm(false))
      storageOK = false;
  }
  runtime.begin(cfg, resume);
}
} // namespace floorctrl
