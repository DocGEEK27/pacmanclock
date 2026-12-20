#pragma once

#include <WiFi.h>
#include <new>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_system.h>
#include <CWPreferences.h>
#include <ezTime.h>
#include "StatusController.h"
#include "SettingsWebPage.h"
#include "CWAutoUpdate.h"

#ifndef CLOCKFACE_NAME
  #define CLOCKFACE_NAME "UNKNOWN"
#endif

WiFiServer server(80);

struct ClockwiseWebServer
{
  String httpBuffer;
  bool force_restart=false;
  std::atomic<bool> localOtaActive{false};
  std::atomic<bool> rebootQueued{false};
  std::atomic<uint32_t> rebootAt{0};

  bool updateBusy() const { return localOtaActive.load() || rebootQueued.load(); }
  struct UploadWork { ClockwiseWebServer* service; WiFiClient client; };
  const char* HEADER_TEMPLATE_D = "X-%s: %d\r\n";
  const char* HEADER_TEMPLATE_S = "X-%s: %s\r\n";
 
  static ClockwiseWebServer *getInstance()
  {
    static ClockwiseWebServer base;
    return &base;
  }

  void startWebServer()
  {
    server.begin();
    StatusController::getInstance()->blink_led(100, 3);
  }

  void stopWebServer()
  {
    server.stop();
  }

  void serviceRestart() {
    if (force_restart ||
        (rebootQueued.load() && int32_t(millis()-rebootAt.load())>=0))
      StatusController::getInstance()->forceRestart();
  }

  void handleHttpRequest()
  {
    WiFiClient client = server.available();
    if (client)
    {
      StatusController::getInstance()->blink_led(100, 1);

      bool uploadOwnsSocket=false;
      const uint32_t requestStarted=millis();
      httpBuffer="";
      while (client.connected() && millis()-requestStarted<1500 && httpBuffer.length()<512)
      {
        if (client.available())
        {
          char c = client.read();
          httpBuffer.concat(c);

          if (c == '\n')
          {
            const int method_pos = httpBuffer.indexOf(' ');
            const int path_pos = httpBuffer.indexOf(' ', method_pos + 1);
            if (method_pos < 0 || path_pos < 0) { httpBuffer = ""; break; }

            String method = httpBuffer.substring(0, method_pos);
            String path = httpBuffer.substring(method_pos + 1, path_pos);
            String key = "";
            String value = "";

            if (path.indexOf('?') > 0)
            {
              key = path.substring(path.indexOf('?') + 1, path.indexOf('='));
              value = decodeValue(path.substring(path.indexOf('=') + 1));
              path = path.substring(0, path.indexOf('?'));
            }

            if (method=="POST" && path=="/firmware" && !key.length())
              uploadOwnsSocket=startLocalUpload(client);
            else
              processRequest(client, method, path, key, value);
            httpBuffer = "";
            break;
          }
        } else {
          delay(1);
        }
      }
      httpBuffer="";
      delay(1);
      if (!uploadOwnsSocket) client.stop();
    }
  }

  static int hexNibble(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
  }

  static String decodeValue(const String& input) {
    String output;
    output.reserve(input.length());
    for (unsigned i=0; i<input.length(); ++i) {
      if (input[i]=='%' && i+2<input.length()) {
        const int hi=hexNibble(input[i+1]), lo=hexNibble(input[i+2]);
        if (hi>=0 && lo>=0) {
          const int value=16*hi+lo;
          // Control characters are not part of Clockwise preferences.
          if (value<32 || value==127) return "";
          output += char(value); i+=2; continue;
        }
      }
      output += input[i];
    }
    return output;
  }

  static void otaReply(WiFiClient& client,const char* status,const char* message) {
    client.printf("HTTP/1.0 %s\r\nContent-Type: text/plain; charset=utf-8\r\nCache-Control: no-store\r\nContent-Length: %u\r\nConnection: close\r\n\r\n%s", status, static_cast<unsigned>(strlen(message)), message);
  }

  static void uploadEntry(void* arg) {
    auto* job=static_cast<UploadWork*>(arg);
    auto* service=job->service;
    service->uploadFirmware(job->client);
    job->client.stop();
    delete job;
    service->localOtaActive.store(false);
    vTaskDelete(nullptr);
  }

  bool startLocalUpload(WiFiClient& client) {
    if (!cwota::enabled()) { otaReply(client,"503 Service Unavailable","Cle de publication absente"); return false; }
    if (rebootQueued.load() || cwota::bootScheduled().load() || localOtaActive.exchange(true)) {
      otaReply(client,"409 Conflict","Une mise a jour est deja en cours."); return false;
    }
    auto& p=cwota::progress();
    p.written.store(0); p.total.store(0); p.target.store(0);
    p.phase.store(cwota::Phase::Header);
    auto* job=new(std::nothrow) UploadWork{this,client};
    if (!job || xTaskCreate(uploadEntry,"pacman_ota",24576,job,1,nullptr)!=pdPASS) {
      // Keep client alive through the error response. Releasing this copy does not close the socket.
      delete job;
      p.phase.store(cwota::Phase::FlashError);
      localOtaActive.store(false);
      otaReply(client,"503 Service Unavailable","Memoire insuffisante pour demarrer la mise a jour.");
      return false;
    }
    return true;
  }

  void progressReply(WiFiClient& client) {
    const auto& p=cwota::progress();
    const auto phase=p.phase.load();
    esp_ota_img_states_t state;
    const auto* part=esp_ota_get_running_partition();
    const bool tracked=!localOtaActive.load() && part && esp_ota_get_state_partition(part,&state)==ESP_OK;
    const bool trial=tracked && (state==ESP_OTA_IMG_NEW || state==ESP_OTA_IMG_PENDING_VERIFY);
    const bool verified=tracked && state==ESP_OTA_IMG_VALID;
    client.printf("HTTP/1.0 200 OK\r\nContent-Type: application/json\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n"
      "{\"phase\":\"%s\",\"release\":%lu,\"target\":%lu,\"written\":%lu,\"total\":%lu,\"trial\":%s,\"verified\":%s,\"reset\":%u}",
      cwota::phaseName(phase),static_cast<unsigned long>(CW_RELEASE_NUMBER),static_cast<unsigned long>(p.target.load()),
      static_cast<unsigned long>(p.written.load()),static_cast<unsigned long>(p.total.load()),trial?"true":"false",
      verified?"true":"false",static_cast<unsigned>(esp_reset_reason()));
  }

  void uploadFirmware(WiFiClient& client,int automatic=-1) {
    auto* progress=automatic<0?&cwota::progress():nullptr;
    struct EndHeader {
      cwota::TransferProgress* p;
      ~EndHeader() { if (p && p->phase.load()==cwota::Phase::Header) p->phase.store(cwota::Phase::Refused); }
    } header{progress};
    if (!cwota::enabled()) { otaReply(client,"503 Service Unavailable","Cle de publication absente");return; }
    String host,origin,marker,contentType;
    uint32_t size=0;
    bool contentLengthSeen=false;
    const uint32_t start=millis();
    for (unsigned line=0;line<32;++line) {
      String h;
      uint8_t c=0;
      do {
        if (h.length()>=320 || millis()-start>=5000 || !cwota::exact(client,&c,1,start)) {
          otaReply(client,"400 Bad Request","En-tetes incomplets");return;
        }
        if (c!='\r' && c!='\n') h+=static_cast<char>(c);
      } while(c!='\n');
      if (!h.length()) {
        if (!host.length() || origin!=String("http://")+host || marker!="1"
            || (automatic<0 && (!contentLengthSeen || contentType!="application/octet-stream"))
            || (automatic>=0 && size!=0)) {
          otaReply(client,"403 Forbidden","Requete de mise a jour refusee");return;
        }
        if(automatic>=0) {
          if(cwauto::set(automatic==1)) otaReply(client,"200 OK","Reglage enregistre.");
          else otaReply(client,"503 Service Unavailable","Canal automatique indisponible.");
          return;
        }
        switch (cwota::receive(client,size,progress)) {
          case cwota::Result::Success:
            otaReply(client,"202 Accepted","Firmware verifie. Redemarrage en cours.");
            cwota::report(progress,cwota::Phase::Reboot);
            rebootAt.store(millis()+1500);
            rebootQueued.store(true);
            return;
          case cwota::Result::Invalid: cwota::report(progress,cwota::Phase::Refused); otaReply(client,"422 Unprocessable Content","Paquet, version ou signature invalide");return;
          case cwota::Result::Transport: cwota::report(progress,cwota::Phase::LinkError); otaReply(client,"408 Request Timeout","Transfert incomplet. Ancienne version conservee.");return;
          case cwota::Result::Pending: cwota::report(progress,cwota::Phase::Busy); otaReply(client,"409 Conflict","Demarrage precedent encore en verification");return;
          default: cwota::report(progress,cwota::Phase::FlashError); otaReply(client,"500 Internal Server Error","Ecriture non validee");return;
        }
      }
      const int colon=h.indexOf(':');
      if(colon<1) { otaReply(client,"400 Bad Request","En-tete invalide");return; }
      String key=h.substring(0,colon),value=h.substring(colon+1);
      key.toLowerCase();value.trim();
      if(key=="host") host=value;
      else if(key=="origin") origin=value;
      else if(key=="x-pacman-update") marker=value;
      else if(key=="content-type") contentType=value;
      else if(key=="transfer-encoding") { otaReply(client,"400 Bad Request","Taille du paquet requise");return; }
      else if(key=="content-length") {
        if(contentLengthSeen || !value.length() || value.length()>7) {
          otaReply(client,"400 Bad Request","Taille invalide");return;
        }
        for(unsigned j=0;j<value.length();++j) {
          if(value[j]<'0' || value[j]>'9') { otaReply(client,"400 Bad Request","Taille invalide");return; }
          size=size*10+unsigned(value[j]-'0');
        }
        contentLengthSeen=true;
      }
    }
    otaReply(client,"431 Request Header Fields Too Large","Trop d'en-tetes");
  }

  void processRequest(WiFiClient client, String method, String path, String key, String value)
  {
    if (method == "GET" && path == "/") {
      client.println("HTTP/1.0 200 OK");
      client.println("Content-Type: text/html; charset=utf-8");
      client.println("Cache-Control: no-store");
      client.println();
      client.println(SETTINGS_PAGE);
    } else if (method == "GET" && path == "/firmware/status") {
      client.printf("HTTP/1.0 200 OK\r\nContent-Type: text/plain; charset=utf-8\r\nCache-Control: no-store\r\nX-Pacman-Release: %lu\r\nX-Pacman-Image: %s\r\nConnection: close\r\n\r\n%s",
                   static_cast<unsigned long>(CW_RELEASE_NUMBER),cwota::releaseMarker,!cwota::enabled()?"disabled":
                   cwauto::available()?(cwauto::get()?"auto-on":"auto-off"):"enabled");
    } else if (method == "GET" && path == "/firmware/progress") {
      progressReply(client);
    } else if (method == "POST" && path == "/firmware/auto" && key=="enabled" && (value=="0" || value=="1")) {
      uploadFirmware(client,value=="1"?1:0);
    } else if (method == "GET" && path == "/get") {
      getCurrentSettings(client);
    } else if (method == "GET" && path == "/read") {
      if (key == "pin") {
        readPin(client, key, value.toInt());
      }
    } else if (method == "POST" && path == "/restart") {
      if (updateBusy()) { otaReply(client,"409 Conflict","Attends la fin de la mise a jour."); return; }
      client.println("HTTP/1.0 204 No Content");
      client.println();
      force_restart = true;
    } else if (method == "POST" && path == "/set") {
      auto* params = ClockwiseParams::getInstance();
      if (key == params->PREF_PACMAN_MONTH_FIRST || key == params->PREF_USE_24H_FORMAT) {
        if (value != "0" && value != "1") {
          client.println("HTTP/1.0 400 Bad Request");
        } else if (key == params->PREF_PACMAN_MONTH_FIRST
                     ? params->savePacmanDateOrder(value == "1")
                     : params->saveClockHourFormat(value == "1")) {
          client.println("HTTP/1.0 204 No Content");
        } else {
          client.println("HTTP/1.0 500 Internal Server Error");
        }
        client.println();
        return;
      }
      params->load();
      //a baby seal has died due this ifs
      if (key == ClockwiseParams::getInstance()->PREF_DISPLAY_BRIGHT) {
        ClockwiseParams::getInstance()->displayBright = value.toInt();
      } else if (key == ClockwiseParams::getInstance()->PREF_WIFI_SSID) {
        ClockwiseParams::getInstance()->wifiSsid = value;
      } else if (key == ClockwiseParams::getInstance()->PREF_WIFI_PASSWORD) {
        ClockwiseParams::getInstance()->wifiPwd = value;
      } else if (key == "autoBright") {   //autoBright=0010,0800
        ClockwiseParams::getInstance()->autoBrightMin = value.substring(0,4).toInt();
        ClockwiseParams::getInstance()->autoBrightMax = value.substring(5,9).toInt();
      } else if (key == ClockwiseParams::getInstance()->PREF_SWAP_BLUE_GREEN) {
        ClockwiseParams::getInstance()->swapBlueGreen = (value == "1");
      } else if (key == ClockwiseParams::getInstance()->PREF_SWAP_BLUE_RED) {
        ClockwiseParams::getInstance()->swapBlueRed = (value == "1");
      } else if (key == ClockwiseParams::getInstance()->PREF_LDR_PIN) {
        ClockwiseParams::getInstance()->ldrPin = value.toInt();
      } else if (key == ClockwiseParams::getInstance()->PREF_TIME_ZONE) {
        ClockwiseParams::getInstance()->timeZone = value;
      } else if (key == ClockwiseParams::getInstance()->PREF_NTP_SERVER) {
        ClockwiseParams::getInstance()->ntpServer = value;
      } else if (key == ClockwiseParams::getInstance()->PREF_CANVAS_FILE) {
        ClockwiseParams::getInstance()->canvasFile = value;
      } else if (key == ClockwiseParams::getInstance()->PREF_CANVAS_SERVER) {
        ClockwiseParams::getInstance()->canvasServer = value;
      } else if (key == ClockwiseParams::getInstance()->PREF_MANUAL_POSIX) {
        ClockwiseParams::getInstance()->manualPosix = value;
      } else if (key == ClockwiseParams::getInstance()->PREF_DISPLAY_ROTATION) {
        ClockwiseParams::getInstance()->displayRotation = value.toInt();
      } else if (key == ClockwiseParams::getInstance()->PREF_DRIVER) {
        ClockwiseParams::getInstance()->driver = value.toInt();
      }  else if (key == ClockwiseParams::getInstance()->PREF_I2CSPEED) {
        ClockwiseParams::getInstance()->i2cSpeed = value.toInt();
      }  else if (key == ClockwiseParams::getInstance()->PREF_E_PIN) {
        ClockwiseParams::getInstance()->E_pin = value.toInt();
      } else {
        client.println("HTTP/1.0 400 Bad Request");
        client.println();
        return;
      }
      ClockwiseParams::getInstance()->save();
      client.println("HTTP/1.0 204 No Content");
      client.println();
    }
  }



  void readPin(WiFiClient client, String key, uint16_t pin) {
    ClockwiseParams::getInstance()->load();

    client.println("HTTP/1.0 204 No Content");
    client.printf(HEADER_TEMPLATE_D, key, analogRead(pin));
    
    client.println();
  }


  void getCurrentSettings(WiFiClient client) {
    ClockwiseParams::getInstance()->load();

    client.println("HTTP/1.0 204 No Content");

    client.printf(HEADER_TEMPLATE_D, ClockwiseParams::getInstance()->PREF_DISPLAY_BRIGHT, ClockwiseParams::getInstance()->displayBright);
    client.printf(HEADER_TEMPLATE_D, ClockwiseParams::getInstance()->PREF_DISPLAY_ABC_MIN, ClockwiseParams::getInstance()->autoBrightMin);
    client.printf(HEADER_TEMPLATE_D, ClockwiseParams::getInstance()->PREF_DISPLAY_ABC_MAX, ClockwiseParams::getInstance()->autoBrightMax);
    client.printf(HEADER_TEMPLATE_D, ClockwiseParams::getInstance()->PREF_SWAP_BLUE_GREEN, ClockwiseParams::getInstance()->swapBlueGreen);
    client.printf(HEADER_TEMPLATE_D, ClockwiseParams::getInstance()->PREF_SWAP_BLUE_RED, ClockwiseParams::getInstance()->swapBlueRed);
    client.printf(HEADER_TEMPLATE_D, ClockwiseParams::getInstance()->PREF_USE_24H_FORMAT, ClockwiseParams::getInstance()->use24hFormat);
    client.printf(HEADER_TEMPLATE_D, ClockwiseParams::getInstance()->PREF_PACMAN_MONTH_FIRST, ClockwiseParams::getInstance()->pacmanMonthFirst);
    client.printf(HEADER_TEMPLATE_D, ClockwiseParams::getInstance()->PREF_LDR_PIN, ClockwiseParams::getInstance()->ldrPin);    
    client.printf(HEADER_TEMPLATE_S, ClockwiseParams::getInstance()->PREF_TIME_ZONE, ClockwiseParams::getInstance()->timeZone.c_str());
    client.printf(HEADER_TEMPLATE_S, ClockwiseParams::getInstance()->PREF_WIFI_SSID, ClockwiseParams::getInstance()->wifiSsid.c_str());
    client.printf(HEADER_TEMPLATE_S, ClockwiseParams::getInstance()->PREF_NTP_SERVER, ClockwiseParams::getInstance()->ntpServer.c_str());
    client.printf(HEADER_TEMPLATE_S, ClockwiseParams::getInstance()->PREF_CANVAS_FILE, ClockwiseParams::getInstance()->canvasFile.c_str());
    client.printf(HEADER_TEMPLATE_S, ClockwiseParams::getInstance()->PREF_CANVAS_SERVER, ClockwiseParams::getInstance()->canvasServer.c_str());
    client.printf(HEADER_TEMPLATE_S, ClockwiseParams::getInstance()->PREF_MANUAL_POSIX, ClockwiseParams::getInstance()->manualPosix.c_str());
    client.printf(HEADER_TEMPLATE_D, ClockwiseParams::getInstance()->PREF_DISPLAY_ROTATION, ClockwiseParams::getInstance()->displayRotation);
    client.printf(HEADER_TEMPLATE_D, ClockwiseParams::getInstance()->PREF_DRIVER, ClockwiseParams::getInstance()->driver);
    client.printf(HEADER_TEMPLATE_D, ClockwiseParams::getInstance()->PREF_I2CSPEED, ClockwiseParams::getInstance()->i2cSpeed);
    client.printf(HEADER_TEMPLATE_D, ClockwiseParams::getInstance()->PREF_E_PIN, ClockwiseParams::getInstance()->E_pin);

    client.printf(HEADER_TEMPLATE_S, "CW_FW_VERSION", CW_FW_VERSION);
    client.printf(HEADER_TEMPLATE_S, "CW_FW_NAME", CW_FW_NAME);
    client.printf(HEADER_TEMPLATE_D, "CW_NTP_READY", ezt::timeStatus() == timeSet ? 1 : 0);
    client.printf(HEADER_TEMPLATE_S, "CLOCKFACE_NAME", CLOCKFACE_NAME);
    client.println();
  }
  
};
