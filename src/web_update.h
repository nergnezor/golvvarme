#pragma once
#ifndef WITH_MATTER
#include "ota.h"
#endif
#include <WebServer.h>
#include <esp_app_desc.h>
#include <esp_app_format.h>
#include <esp_ota_ops.h>

namespace floorctrl {
namespace webUpdate {
// ESP-IDF places this marker immediately after the app descriptor in the first segment.
__attribute__((section(".rodata_custom_desc"), used))
#ifdef WITH_MATTER
static const char variant[] = "golvvarme-oled-matter-v1";
#else
static const char variant[] = "golvvarme-esp32dev-oled-v1";
#endif
constexpr size_t descriptorOffset = sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t);
constexpr size_t markerOffset = descriptorOffset + sizeof(esp_app_desc_t);
static_assert(markerOffset == 288, "Update the firmware file readers");

String buildId() {
  const auto *digest = esp_app_get_description()->app_elf_sha256;
  char id[17];
  for (int i = 0; i < 8; ++i)
    snprintf(id + i * 2, 3, "%02x", digest[i]);
  return String(id);
}

bool stopped() {
  const auto state = runtime.snapshot();
#ifndef WITH_MATTER
  if (ota) return false;
#endif
  if (!storageOK || !state.watchdogOK || state.armed || state.out.pump || prefs.wasArmed())
    return false;
  for (bool valve : state.out.valve)
    if (valve)
      return false;
  return true;
}

struct Transfer {
  const esp_partition_t *slot = nullptr;
  esp_ota_handle_t handle = 0;
  int status = 400;
  bool writing = false;

  void fail(int code) {
    if (writing)
      esp_ota_abort(handle);
    writing = false;
    status = code;
  }

  void receive(WebServer &http) {
    if (!http.hasRaw())
      return;
    auto &chunk = http.raw();
    if (chunk.status == RAW_START) {
      fail(401);
      if (!service::allowed(http) && (password.length() < 16 || !http.authenticate("admin", password.c_str())))
        return;
      if (nonce.length() != 48 || http.header("X-Control") != nonce)
        return fail(403);
      if (!stopped())
        return fail(409);
      slot = esp_ota_get_next_update_partition(nullptr);
      const int length = http.clientContentLength();
      if (!slot || length < 4096 || size_t(length) > slot->size)
        return fail(413);
      status = 100;
      return;
    }
    if (status != 100)
      return;
    if (chunk.status == RAW_ABORTED)
      return fail(400);
    if (chunk.status == RAW_WRITE) {
      if (!writing) {
        if (chunk.currentSize < markerOffset + sizeof variant || chunk.buf[0] != 0xe9 ||
            memcmp(chunk.buf + markerOffset, variant, sizeof variant))
          return fail(422);
        if (esp_ota_begin(slot, OTA_WITH_SEQUENTIAL_WRITES, &handle) != ESP_OK)
          return fail(500);
        writing = true;
      }
      if (esp_ota_write(handle, chunk.buf, chunk.currentSize) != ESP_OK)
        fail(500);
    }
    if (chunk.status == RAW_END) {
      if (!writing || chunk.totalSize != size_t(http.clientContentLength()))
        return fail(400);
      writing = false;
      status = esp_ota_end(handle) == ESP_OK ? 200 : 422;
    }
  }

  void finish(WebServer &http) {
    if (!http.hasRaw() || status == 100)
      fail(400);
    const int result = status;
    status = 400;
    if (result == 401) {
      http.requestAuthentication(DIGEST_AUTH, "Golv");
      return;
    }
    if (result != 200)
      return http.send(result, "text/plain", "Uppdateringen avbröts");
    if (!stopped())
      return http.send(409);
    if (esp_ota_set_boot_partition(slot) != ESP_OK)
      return http.send(500);
    http.send(200, "text/plain", "OK");
    delay(500);
    ESP.restart();
  }
};
static Transfer transfer;
} // namespace webUpdate
} // namespace floorctrl
