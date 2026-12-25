#pragma once
#include <esp_task_wdt.h>
#include <esp_timer.h>
#include <esp_idf_version.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include "sensors.h"
#include "relays.h"
namespace floorctrl {
inline uint32_t clockMs() { return uint32_t(esp_timer_get_time() / 1000); }
class Runtime {
  Controller state;
  Sensors sensors;
  Relays relays;
  StaticSemaphore_t storage;
  SemaphoreHandle_t mutex = nullptr;
  StaticTask_t task;
  // ESP-IDF specifies task stack size in bytes.
  StackType_t stack[6144 / sizeof(StackType_t)];
  struct Guard {
    SemaphoreHandle_t m;
    explicit Guard(SemaphoreHandle_t m) : m(m) { xSemaphoreTake(m, portMAX_DELAY); }
    ~Guard() { xSemaphoreGive(m); }
  };
  void run() {
#if ESP_IDF_VERSION_MAJOR >= 5
    esp_task_wdt_config_t wdt = {15000, 0, true};
    esp_err_t w = esp_task_wdt_init(&wdt);
    if (w == ESP_ERR_INVALID_STATE)
      w = esp_task_wdt_reconfigure(&wdt);
#else
    esp_err_t w = esp_task_wdt_init(15, true);
#endif
    const bool registered = w == ESP_OK && esp_task_wdt_add(nullptr) == ESP_OK;
    {
      Guard guard(mutex);
      state.watchdogOK = registered;
      if (!registered)
        state.armed = false;
    }
    Batch b;
    for (;;) {
      bool healthy = registered && esp_task_wdt_reset() == ESP_OK;
      // Bus traffic happens outside the lock. No network, flash writes or heap here.
      bool updated = sensors.poll(clockMs(), b);
      {
        Guard guard(mutex);
        if (!healthy) {
          state.watchdogOK = false;
          state.armed = false;
        }
        if (updated)
          state.accept(b, clockMs());
        else
          state.tick(clockMs());
        relays.write(state.out);
      }
      vTaskDelay(pdMS_TO_TICKS(50));
    }
  }

public:
  void begin(const Settings &cfg, bool resume) {
    mutex = xSemaphoreCreateMutexStatic(&storage);
    ESP_ERROR_CHECK(mutex ? ESP_OK : ESP_FAIL);
    state.configure(cfg, true);
    if (resume)
      relays.prepare(cfg.managed);
    state.armed = resume;
    auto handle = xTaskCreateStaticPinnedToCore(
        [](void *self) {  static_cast<Runtime  *>(self)->run(); }, "floor-control", sizeof stack,
        this, 3, stack, &task, tskNO_AFFINITY);
    ESP_ERROR_CHECK(handle ? ESP_OK : ESP_FAIL);
  }
  Controller snapshot() {
    Guard guard(mutex);
    return state;
  }
  void configure(const Settings &cfg) {
    Guard guard(mutex);
    state.configure(cfg);
    state.tick(clockMs());
    relays.write(state.out);
  }
  void stop() {
    Guard guard(mutex);
    state.armed = false;
    state.tick(clockMs());
    relays.write(state.out);
  }
  bool arm() {
    Guard guard(mutex);
    if (!state.ready(clockMs()))
      return false;
    relays.prepare(state.cfg.managed);
    state.configure(state.cfg, true);
    state.armed = true;
    state.tick(clockMs());
    relays.write(state.out);
    return true;
  }
};
} // namespace floorctrl
