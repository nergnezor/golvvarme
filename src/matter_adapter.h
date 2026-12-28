#pragma once
#include "app.h"
#include <Matter.h>

namespace floorctrl {
// Arduino 3.3.13 caches 16 C and OFF on begin(). If a persisted attribute
// already equals the requested value, its setter does not refresh this cache.
class ZoneThermostat : public MatterThermostat {
public:
  bool readPersisted() {
    using namespace chip::app::Clusters;
    esp_matter_attr_val_t heat{}, mode{};
    if (!getAttributeVal(Thermostat::Id, Thermostat::Attributes::OccupiedHeatingSetpoint::Id, &heat) ||
        !getAttributeVal(Thermostat::Id, Thermostat::Attributes::SystemMode::Id, &mode))
      return false;
    heatingSetpointTemperature = heat.val.i16;
    currentMode = static_cast<ThermostatMode_t>(mode.val.u8);
    return true;
  }
};
ZoneThermostat thermostats[N];
bool matterReady;
bool publishZone(unsigned i) {
  auto mode = cfg.enabled[i] ? MatterThermostat::THERMOSTAT_MODE_HEAT
                             : MatterThermostat::THERMOSTAT_MODE_OFF;
  auto &t = thermostats[i];
  return t.setHeatingSetpoint(cfg.target[i]) && t.setMode(mode) && t.getMode() == mode &&
         fabs(t.getHeatingSetpoint() - cfg.target[i]) <= 0.02;
}
void startMatter() {
  // Use fresh per-boot commissioning credentials instead of the SDK test PIN.
  bool configured = false;
  for (int attempt = 0; attempt < 8 && !configured; ++attempt)
    configured = Matter.setSetupPasscode(1 + esp_random() % 99999998u);
  if (!configured || !Matter.setSetupDiscriminator(esp_random() & 0xfff))
    return;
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
  if (!Matter.isStackStarted())
    return;
  for (unsigned i = 0; i < N; i++) {
    if (!thermostats[i].readPersisted() || !publishZone(i))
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
