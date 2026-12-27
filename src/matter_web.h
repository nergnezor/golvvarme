#pragma once
#include "matter_adapter.h"
#include "matter_page.h"
#include "qr_asset.h"
#include <app/server/Server.h>
#include <platform/CHIPDeviceLayer.h>

namespace floorctrl {
bool matterAdmin() {
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("X-Frame-Options", "DENY");
  server.sendHeader("Referrer-Policy", "no-referrer");
  if (WiFi.status() != WL_CONNECTED) {
    server.send(403, "text/plain", "Stäng reservnätet och anslut via hemnätet.");
    return false;
  }
  if (service::allowed(server))return true;
  if (server.header("X-Service").length()){
    server.send(403);
    return false;
  }
  if (password.length() >= 16 && server.authenticate("admin", password.c_str()))
    return true;
  server.requestAuthentication(DIGEST_AUTH, "Golv");
  return false;
}

void matterResponse(bool reveal) {
  if (!matterAdmin())
    return;
  if (reveal && (nonce.length() != 48 || server.header("X-Control") != nonce)) {
    server.send(403);
    return;
  }
  bool ready = matterReady && Matter.isStackStarted();
  bool paired = false, window = false;
  if (ready) {
    auto &platform = chip::DeviceLayer::PlatformMgr();
    platform.LockChipStack();
    auto &manager = chip::Server::GetInstance().GetCommissioningWindowManager();
    paired = Matter.isDeviceCommissioned();
    if (reveal && !paired && !manager.IsCommissioningWindowOpen()) {
      manager.OpenBasicCommissioningWindow(chip::System::Clock::Seconds16(300),
                                           chip::CommissioningWindowAdvertisement::kDnssdOnly);
    }
    window = manager.IsCommissioningWindowOpen();
    platform.UnlockChipStack();
  }
  JsonDocument result;
  result["nonce"] = nonce;
  result["ready"] = ready;
  result["paired"] = paired;
  result["open"] = window;
  if (reveal && ready && !paired && window) {
    String url = Matter.getOnboardingQRCodeUrl();
    int pos = url.indexOf("?data=");
    if (pos >= 0)
      result["payload"] = url.substring(pos + 6);
    result["code"] = Matter.getManualPairingCode();
  }
  String body;
  serializeJson(result, body);
  server.send(200, "application/json", body);
}

void matterRoutes() {
  server.on("/service/matter", HTTP_GET, []{
    server.sendHeader("X-Frame-Options","DENY");
    server.sendHeader("Cache-Control","no-store");
    server.send_P(200,"text/html; charset=utf-8",matterPage);
  });
  server.on("/matter", HTTP_GET, [] {
    if (matterAdmin()) {
      server.sendHeader(
          "Content-Security-Policy",
          "default-src 'none'; script-src 'self' 'unsafe-inline'; connect-src 'self'; style-src "
          "'unsafe-inline'; frame-ancestors 'none'; base-uri 'none'");
      server.send_P(200, "text/html; charset=utf-8", matterPage);
    }
  });
  server.on("/matter/qr.js", HTTP_GET, [] {
    server.send_P(200, "application/javascript", qrJs);
  });
  server.on("/api/matter", HTTP_GET, [] { matterResponse(false); });
  server.on("/api/matter/pair", HTTP_POST, [] { matterResponse(true); });
}
} // namespace floorctrl
