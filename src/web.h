#pragma once
#include "app.h"
#include "service.h"
#include <WebServer.h>
#include <ArduinoJson.h>
#include "page.h"
#ifdef WITH_OLED
#include "web_update.h"
#include "web_plan.h"
#endif

#ifdef WITH_MATTER
#include "matter_adapter.h"
#endif
namespace floorctrl {
WebServer server(80);
}
#ifdef WITH_MATTER
#include "matter_web.h"
#endif
namespace floorctrl {
String statusJSON() {
  const auto state = runtime.snapshot();
  JsonDocument d;
#ifdef WITH_MATTER
  d["matterReady"] = matterReady;
  d["matterStack"] = Matter.isStackStarted();
#endif
  d["armed"] = state.armed;
  const bool demo = showDemo(state, demoRequested);
  d["demo"] = demo;
  const float hour = demoHour();
#ifdef WITH_OLED
  d["oledBuild"] = webUpdate::buildId();
  d["firmwareType"] = webUpdate::variant;
  d["canUpdate"] = webUpdate::stopped();
  d["displayFrames"] = displayFrames.load();
  d["displayLate"] = displayLate.load();
  d["displayErrors"] = displayErrors.load();
  d["displayContrast"] = displayContrast.load();
#endif
  d["storage"] = storageOK;
  d["watchdog"] = state.watchdogOK;
  d["managed"] = cfg.managed;
  d["pump"] = state.out.pump;
  d["delay"] = cfg.seconds;
  d["ageMs"] = state.haveSample ? clockMs() - state.lastSample : UINT32_MAX;
  d["nonce"] = nonce;
  d["overflow"] = state.batch.extra;
  auto sensors = d["sensors"].to<JsonArray>();
  for (unsigned j = 0; j < state.batch.found; j++) {
    auto m = sensors.add<JsonObject>();
    m["id"] = hexId(state.batch.seen[j]);
    m["c"] = state.batch.measured[j];
  }
  auto rooms = d["zones"].to<JsonArray>();
  for (unsigned i = 0; i < N; i++) {
    auto z = rooms.add<JsonObject>();
    z["name"] = labels[i];
    z["id"] = hexId(cfg.rom[i]);
    z["target"] = cfg.target[i];
    z["offset"] = cfg.offset[i];
    z["enabled"] = cfg.enabled[i];
    z["valve"] = state.out.valve[i];
    z["demand"] = state.zones[i].demand;
    z["valid"] = state.zones[i].valid;
    z["c"] = state.temperature(i);
    const float shown = demo ? demoTemperature(i, hour) : state.temperature(i);
    z["shown"] = shown;
    z["heating"] = demo ? shown <= cfg.target[i] - 0.5f
                         : state.out.valve[i] && (!cfg.managed || state.out.pump);
  }
  String result;
  serializeJson(d, result);
  return result;
}
bool change(JsonDocument &d, bool local) {
  if (!local && d["all"].is<bool>() && d["all"].as<bool>()) {
    if (!d["target"].is<float>() || !targetOK(d["target"].as<float>()))
      return false;
    Settings next = cfg;
    for (float &target : next.target)
      target = d["target"].as<float>();
    if (!save(next))
      return false;
#ifdef WITH_MATTER
    for (unsigned i = 0; i < N && matterReady; ++i)
      matterReady = publishZone(i);
#endif
    return true;
  }
  if (!d["zone"].is<unsigned>())
    return false;
  unsigned i = d["zone"].as<unsigned>() - 1;
  if (i >= N)
    return false;
  Settings next = cfg;
  if (d["target"].is<float>())
    next.target[i] = d["target"].as<float>();
  else if (!d["target"].isNull())
    return false;
  if (d["enabled"].is<bool>())
    next.enabled[i] = d["enabled"].as<bool>();
  else if (!d["enabled"].isNull())
    return false;
  if (!d["id"].isNull() || !d["offset"].isNull()) {
    if (!local || runtime.snapshot().armed)
      return false;
    if (!d["id"].isNull()) {
      String id = d["id"].as<String>();
      id.toUpperCase();
      uint64_t value = strtoull(id.c_str(), nullptr, 16);
      if (hexId(value) != id)
        return false;
      next.rom[i] = value;
    }
    if (!d["offset"].isNull()) {
      if (!d["offset"].is<float>())
        return false;
      next.offset[i] = d["offset"].as<float>();
    }
  }
  if (next.target[i] == cfg.target[i] && next.enabled[i] == cfg.enabled[i] &&
      next.rom[i] == cfg.rom[i] && next.offset[i] == cfg.offset[i])
    return true;
  if (!save(next))
    return false;
#ifdef WITH_MATTER
  if (matterReady) {
    matterReady = publishZone(i);
  }
#endif
  return true;
}
bool auth() {
  if (service::allowed(server)){
    server.sendHeader("Cache-Control","no-store");
    return true;
  }
  if (server.hasHeader("X-Service") && server.header("X-Service").length()){
    server.send(403);
    return false;
  }
  if (password.length() >= 16 && server.authenticate("admin", password.c_str())) {
    server.sendHeader("Cache-Control", "no-store");
    return true;
  }
  server.requestAuthentication(DIGEST_AUTH, "Golv");
  return false;
}
void startWeb() {
  const char *headers[] = {"X-Control","X-Service"};
  server.collectHeaders(headers, 2);
  server.on("/service",HTTP_GET,[]{
    server.sendHeader("Cache-Control","no-store");
    server.sendHeader("X-Frame-Options","DENY");
    server.send_P(200,"text/html; charset=utf-8",page);
  });
#ifdef WITH_OLED
  server.on("/api/service",HTTP_POST,[]{
    service::manage(server,webUpdate::stopped());
  });
#endif
  server.on("/", HTTP_GET, [] {
    server.sendHeader("X-Frame-Options","DENY");
    if (auth())
      server.send_P(200, "text/html; charset=utf-8", page);
  });
  server.on("/api/status", HTTP_GET, [] {
    if (auth())
      server.send(200, "application/json", statusJSON());
  });
  server.on("/api/demo", HTTP_GET, [] {
    if (!auth())
      return;
    if (!showDemo(runtime.snapshot(), demoRequested)) {
      server.send(404);
      return;
    }
    const float end = demoHour();
    String history;
    history.reserve(3600);
    history += '[';
    for (unsigned i = 0; i < N; ++i) {
      history += i ? ",[" : "[";
      for (unsigned h = 0; h <= weekHours; ++h) {
        if (h)
          history += ',';
        history += int(lroundf(10 * demoTemperature(i, end - weekHours + h)));
      }
      history += ']';
    }
    history += ']';
    server.send(200, "application/json", history);
  });
  server.on("/api/zone", HTTP_POST, [] {
    if (!auth())
      return;
    if (server.header("X-Control") != nonce) {
      server.send(403);
      return;
    }
    JsonDocument d;
    if (server.arg("plain").length() > 256 || deserializeJson(d, server.arg("plain")) ||
        !change(d, false)) {
      server.send(400, "text/plain", "Ogiltig zon eller inställning");
      return;
    }
    server.send(200, "application/json", statusJSON());
  });
#ifdef WITH_OLED
  server.on("/api/week", HTTP_GET, [] {
    if (!auth()) return;
    static float copy[N][64];
    portENTER_CRITICAL(&mirrorLock);
    const bool ok = mirrorOK && uint32_t(clockMs() - mirrorTime) < 1500;
    memcpy(copy, weekData, sizeof copy);
    portEXIT_CRITICAL(&mirrorLock);
    if (!ok) return server.send(503);
    server.send_P(200, "application/octet-stream", reinterpret_cast<const char*>(copy), sizeof copy);
  });
  server.on("/api/oled",HTTP_GET,[]{
    if(!auth())return;
    static uint8_t snapshot[sizeof mirror];
    portENTER_CRITICAL(&mirrorLock);
    const bool ok=mirrorOK;
    const auto sent=mirrorTime;
    memcpy(snapshot,mirror,sizeof mirror);
    portEXIT_CRITICAL(&mirrorLock);
    if(!ok || uint32_t(clockMs()-sent)>1500)return server.send(503);
    server.send_P(200,"application/octet-stream",reinterpret_cast<const char*>(snapshot),sizeof snapshot);
  });
  server.on("/api/plan", HTTP_GET, [] {
    if (auth())
      server.send(200, "application/json", planJSON());
  });
  server.on("/api/plan", HTTP_POST, [] {
    if (!auth())
      return;
    if (nonce.length() != 48 || server.header("X-Control") != nonce)
      return server.send(403);
    server.send(applyLayout(server.arg("plain"), true) ? 200 : 400);
  });
  server.on("/api/firmware", HTTP_POST, [] { webUpdate::transfer.finish(server); },
            [] { webUpdate::transfer.receive(server); });
#endif
#ifdef WITH_MATTER
  matterRoutes();
#endif
  server.begin();
  online = true;
}
} // namespace floorctrl
