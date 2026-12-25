#pragma once
#include <driver/gpio.h>
#include "pump.h"
namespace floorctrl {
class Relays {
  const gpio_num_t pins[N + 1] = {GPIO_NUM_18, GPIO_NUM_19, GPIO_NUM_21,
                                  GPIO_NUM_22, GPIO_NUM_23, GPIO_NUM_25};
  bool active = false, pumpPin = false;

public:
  void prepare(bool managed) {
    for (unsigned i = 0; i < N + unsigned(managed); ++i) {
      // Preload the inactive level before enabling output.
      ESP_ERROR_CHECK(gpio_set_level(pins[i], 1));
      ESP_ERROR_CHECK(gpio_set_direction(pins[i], GPIO_MODE_OUTPUT));
    }
    active = true;
    pumpPin = managed;
  }
  void write(const Outputs &out) {
    if (!active)
      return;
    if (pumpPin && !out.pump)
      gpio_set_level(pins[N], 1);
    for (unsigned i = 0; i < N; i++)
      gpio_set_level(pins[i], !out.valve[i]);
    if (pumpPin && out.pump)
      gpio_set_level(pins[N], 0);
  }
};
} // namespace floorctrl
