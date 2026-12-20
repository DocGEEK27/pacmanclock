#include <Arduino.h>
#include <algorithm>
#include <esp_ota_ops.h>
#include <esp_timer.h>
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>

// Clockface
#include <Clockface.h>
// Commons
#include <WiFiController.h>
#include <CWDateTime.h>
#include <CWPreferences.h>
#include <CWWebServer.h>
#include <StatusController.h>

#define MIN_BRIGHT_DISPLAY_ON 4
#define MIN_BRIGHT_DISPLAY_OFF 0

#define ESP32_LED_BUILTIN 2

MatrixPanel_I2S_DMA *dma_display = nullptr;

Clockface *clockface;

WiFiController wifi;
CWDateTime cwDateTime;

// Do not accept an OTA image in Arduino init, before the clock actually runs.
extern "C" bool verifyRollbackLater() { return true; }
static esp_timer_handle_t otaTrialTimer=nullptr;
static bool otaTrial=false;
static bool matrixReady=false;
static uint32_t firstHealthyAt=0;

static void startOtaTrial() {
  esp_ota_img_states_t state;
  const auto* part=esp_ota_get_running_partition();
  if (!part || esp_ota_get_state_partition(part,&state)!=ESP_OK || state!=ESP_OTA_IMG_PENDING_VERIFY)
    return;
  otaTrial=true;
  const esp_timer_create_args_t args={[](void*) {
    if (esp_ota_check_rollback_is_possible()) esp_ota_mark_app_invalid_rollback_and_reboot();
  },nullptr,ESP_TIMER_TASK,"ota_trial",false};
  if (esp_timer_create(&args,&otaTrialTimer)==ESP_OK)
    esp_timer_start_once(otaTrialTimer,120000000);
}

static void confirmOtaTrial() {
  if (!otaTrial) return;
  if (!matrixReady || !wifi.isConnected()) { firstHealthyAt=0; return; }
  if (!firstHealthyAt) firstHealthyAt=millis();
  if (millis()-firstHealthyAt<5000) return;
  if (esp_ota_mark_app_valid_cancel_rollback()==ESP_OK) {
    otaTrial=false;
    if(otaTrialTimer) {
      esp_timer_stop(otaTrialTimer);
      esp_timer_delete(otaTrialTimer);
      otaTrialTimer=nullptr;
    }
  }
}

bool autoBrightEnabled;
long autoBrightMillis = 0;
uint8_t currentBrightSlot = -1;

bool isValidI2SSpeed(uint32_t speed) {
  return speed == 8000000 || speed == 16000000 || speed == 20000000;
}

bool isValidDriver(uint32_t drv) {
  return drv >= 0 && drv <= 5;
}



void displaySetup(bool swapBlueGreen, bool swapBlueRed, uint8_t displayBright, uint8_t displayRotation, uint8_t driver, uint32_t i2cSpeed, uint8_t E_pin)
{
  HUB75_I2S_CFG mxconfig(64, 64, 1);

  if (swapBlueGreen)
  {
    // Swap Blue and Green pins because the panel is RBG instead of RGB.
    mxconfig.gpio.b1 = 26;
    mxconfig.gpio.b2 = 12;
    mxconfig.gpio.g1 = 27;
    mxconfig.gpio.g2 = 13;
  }

  if (swapBlueRed)
  {
    // Swap Blue and Red pins. 
    mxconfig.gpio.b1 = 25;
    mxconfig.gpio.b2 = 14;
    mxconfig.gpio.r1 = 27;
    mxconfig.gpio.r2 = 13;
  }

  mxconfig.gpio.e = E_pin;
  mxconfig.clkphase = false;

  if (isValidDriver(driver)) {
    mxconfig.driver = static_cast<HUB75_I2S_CFG::shift_driver>(driver);
  } else {
    Serial.printf("[ERROR] Invalid driver from config:%d\n", driver);
  }
  if (isValidI2SSpeed(i2cSpeed)) {
    mxconfig.i2sspeed = static_cast<HUB75_I2S_CFG::clk_speed>(i2cSpeed);
  } else {
    Serial.printf("[ERROR] Invalid I2S speed from config:%d\n", i2cSpeed);
  }

  // Display Setup
  dma_display = new MatrixPanel_I2S_DMA(mxconfig);
  matrixReady=dma_display->begin();
  dma_display->setBrightness8(displayBright);
  dma_display->clearScreen();
  dma_display->setRotation(displayRotation);
}

void automaticBrightControl()
{
  if (autoBrightEnabled) {
    if (millis() - autoBrightMillis > 3000)
    {
      int16_t currentValue = analogRead(ClockwiseParams::getInstance()->ldrPin);

      uint16_t ldrMin = ClockwiseParams::getInstance()->autoBrightMin;
      uint16_t ldrMax = ClockwiseParams::getInstance()->autoBrightMax;

      const uint8_t minBright = (currentValue < ldrMin ? MIN_BRIGHT_DISPLAY_OFF : MIN_BRIGHT_DISPLAY_ON);
      uint8_t maxBright = ClockwiseParams::getInstance()->displayBright;

      uint8_t slots = 10; //10 slots
      uint8_t mapLDR = map(currentValue > ldrMax ? ldrMax : currentValue, ldrMin, ldrMax, 1, slots);
      uint8_t mapBright = map(mapLDR, 1, slots, minBright, maxBright);

      // Serial.printf("LDR: %d, mapLDR: %d, Bright: %d\n", currentValue, mapLDR, mapBright);
      if(abs(currentBrightSlot - mapLDR ) >= 2 || mapBright == 0){
           dma_display->setBrightness8(mapBright);
           currentBrightSlot=mapLDR;
          //  Serial.printf("setBrightness: %d , Update currentBrightSlot to %d\n", mapBright, mapLDR);
      }
      autoBrightMillis = millis();
    }
  }
}

void setup()
{
  Serial.begin(115200);
  startOtaTrial();
  pinMode(ESP32_LED_BUILTIN, OUTPUT);

  StatusController::getInstance()->blink_led(5, 100);

  ClockwiseParams::getInstance()->load();

  pinMode(ClockwiseParams::getInstance()->ldrPin, INPUT);

  uint8_t driver = ClockwiseParams::getInstance()->driver;
  uint32_t i2cSpeed = ClockwiseParams::getInstance()->i2cSpeed;
  uint8_t E_pin = ClockwiseParams::getInstance()->E_pin;
  
  displaySetup(ClockwiseParams::getInstance()->swapBlueGreen, ClockwiseParams::getInstance()->swapBlueRed, ClockwiseParams::getInstance()->displayBright, ClockwiseParams::getInstance()->displayRotation, driver, i2cSpeed, E_pin);
  clockface = new Clockface(dma_display);

  autoBrightEnabled = (ClockwiseParams::getInstance()->autoBrightMax > 0);

  StatusController::getInstance()->clockwiseLogo();
  delay(1000);

  StatusController::getInstance()->wifiConnecting();
  if (wifi.begin())
  {
    StatusController::getInstance()->ntpConnecting();
    cwDateTime.begin(ClockwiseParams::getInstance()->timeZone.c_str(), 
        ClockwiseParams::getInstance()->use24hFormat, 
        ClockwiseParams::getInstance()->ntpServer.c_str(),
        ClockwiseParams::getInstance()->manualPosix.c_str());
    clockface->setup(&cwDateTime);
  }
}

static void paintOtaProgress() {
  const auto& p=cwota::progress();
  const auto phase=p.phase.load();
  const bool active=phase==cwota::Phase::Header || phase==cwota::Phase::Signature ||
      phase==cwota::Phase::Prepare || phase==cwota::Phase::Write ||
      phase==cwota::Phase::Verify || phase==cwota::Phase::Reboot;
  static bool wasActive=false;
  static uint32_t lastDraw=0;
  if(!matrixReady || (!active && !wasActive)) return;
  if(active && millis()-lastDraw<100) return;
  lastDraw=millis();
  const uint32_t total=p.total.load(), done=p.written.load();
  dma_display->fillRect(2,62,60,2,0x0016);
  if(active && phase==cwota::Phase::Write && total)
    dma_display->fillRect(2,62,std::min<uint32_t>(60,60*done/total),2,0xFE40);
  else if(active && phase==cwota::Phase::Reboot)
    dma_display->fillRect(2,62,60,2,0xC7BF);
  else if(active)
    dma_display->fillRect(2+(lastDraw/90)%54,62,7,2,0xFE40);
  wasActive=active;
}

void loop()
{
  ClockwiseWebServer::getInstance()->serviceRestart();
  wifi.handleImprovWiFi();

  if (wifi.isConnected())
  {
    ClockwiseWebServer::getInstance()->handleHttpRequest();
    ezt::events();
  }

  if (wifi.connectionSucessfulOnce)
  {
    clockface->update();
    paintOtaProgress();
    confirmOtaTrial();
  }

  automaticBrightControl();
  if (!otaTrial && !ClockwiseWebServer::getInstance()->updateBusy()) cwauto::tick();
}
