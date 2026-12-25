#pragma once
#include "app.h"
#include <Matter.h>

namespace floorctrl {
MatterThermostat thermostats[N];
bool matterReady;
bool publishZone(unsigned i) {
  auto mode = cfg.enabled[i] ? MatterThermostat::THERMOSTAT_MODE_HEAT
                             : MatterThermostat::THERMOSTAT_MODE_OFF;
  auto &t = thermostats[i];
  return t.setHeatingSetpoint(cfg.target[i]) && t.setMode(mode) && t.getMode() == mode &&
         fabs(t.getHeatingSetpoint() - cfg.target[i]) <= 0.02;
}
void startMatter() {
  for (auto &t : thermostats) {
    if (!t.begin(MatterThermostat::THERMOSTAT_SEQ_OP_HEATING))
      return;
    t.onChangeHeatingSetpoint([](double value) { return targetOK(value); });
    t.onChangeMode([](MatterThermostat::ThermostatMode_t m) {
      return m == MatterThermostat::THERMOSTAT_MODE_HEAT ||
             m == MatterThermostat::THERMOSTAT_MODE_OFF;
    });
  }
  Matter.begin();
  for (unsigned i = 0; i < N; i++) {
    if (!publishZone(i))
      return;
  }
  matterReady = true;
}
void syncMatter() {
  if (!matterReady)
    return;
  auto state = runtime.snapshot();
  Settings next = cfg;
  bool changed = false;
  for (unsigned i = 0; i < N; i++) {
    auto &t = thermostats[i];
    if (isfinite(state.temperature(i)))
      t.setLocalTemperature(state.temperature(i));
    float target = t.getHeatingSetpoint();
    bool enabled = t.getMode() == MatterThermostat::THERMOSTAT_MODE_HEAT;
    if (targetOK(target) && (fabs(target - cfg.target[i]) > 0.02 || enabled != cfg.enabled[i])) {
      next.target[i] = target;
      next.enabled[i] = enabled;
      changed = true;
    }
  }
  if (changed && !save(next))
    matterReady = false;
}
} // namespace floorctrl
