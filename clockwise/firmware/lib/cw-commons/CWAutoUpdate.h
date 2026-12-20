#pragma once
#include "CWOta.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Preferences.h>
#include <atomic>

// Deployment opts in at build time with an HTTPS endpoint and CA trust anchor.
// An individual clock still opts in separately. No hardcoded external traffic.
#if __has_include("PacManUpdateChannel.h")
#include "PacManUpdateChannel.h"
#else
static constexpr char CW_OTA_RELEASE_URL[]="";
static constexpr char CW_OTA_ROOT_CA[]="";
#endif

namespace cwauto {
inline bool available() {
  return cwota::enabled() && strncmp(CW_OTA_RELEASE_URL,"https://",8)==0
         && CW_OTA_ROOT_CA[0]!='\0';
}
inline bool get() {
  if(!available())return false;
  Preferences p;
  if(!p.begin("pacman-ota",true))return false;
  const bool active=p.getBool("automatic",false);
  p.end();
  return active;
}
inline bool set(bool active) {
  if(!available())return false;
  Preferences p;
  if(!p.begin("pacman-ota",false))return false;
  const bool saved=p.putBool("automatic",active)==1;
  p.end();
  return saved;
}
inline std::atomic<bool>& activeTask() { static std::atomic<bool> running(false);return running; }
inline void checkRelease(void*) {
  bool installed=false;
  {
    WiFiClientSecure client;
    client.setCACert(CW_OTA_ROOT_CA);
    HTTPClient http;
    http.setConnectTimeout(5000);
    http.setTimeout(5000);
    // The configured endpoint must provide Content-Length and no redirect.
    http.useHTTP10(true);
    http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
    if(get() && http.begin(client,CW_OTA_RELEASE_URL)) {
      if(http.GET()==200) {
        const int size=http.getSize();
        if(size>0 && static_cast<uint32_t>(size)<=cwota::maximumPackage) {
          installed=cwota::receive(http.getStream(),static_cast<uint32_t>(size))==cwota::Result::Success;
        }
      }
      http.end();
    }
  }
  activeTask().store(false);
  if(installed) { delay(1000);ESP.restart(); }
  vTaskDelete(nullptr);
}
inline void tick() {
  if(!available() || WiFi.status()!=WL_CONNECTED || millis()<60000) return;
  static uint32_t last=0;
  static bool checked=false;
  if((checked && millis()-last<86400000UL) || activeTask().load()) return;
  // Avoid opening NVS each 75 ms tick, even with automatic mode disabled.
  static uint32_t lastPreference=0;
  if(millis()-lastPreference<10000) return;
  lastPreference=millis();
  if(!get())return;
  activeTask().store(true);
  if(xTaskCreate(checkRelease,"pacman_ota",10240,nullptr,1,nullptr)==pdPASS) {
    last=millis();checked=true;
  } else activeTask().store(false);
}
} // namespace cwauto
