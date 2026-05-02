#include <Arduino.h>
#include <HalDisplay.h>
#include <HalGPIO.h>
#include <HalPowerManager.h>
#include <HalStorage.h>
#include <HalSystem.h>
#include <Logging.h>
#include <SPI.h>
#include <esp_ota_ops.h>

// Font includes (only UI fonts needed for launcher)
#include <EpdFont.h>
#include <EpdFontFamily.h>
#include <builtinFonts/ubuntu_10_regular.h>
#include <builtinFonts/ubuntu_10_bold.h>
#include <builtinFonts/ubuntu_12_regular.h>
#include <builtinFonts/ubuntu_12_bold.h>

#include <cstring>
#include <memory>
#include <vector>
#include <string>

#include "fontIds.h"
#include "MappedInputManager.h"
#include "activities/Activity.h"
#include "activities/ActivityManager.h"
#include "activities/MenuActivity.h"
#include "installer/SdInstaller.h"
#include "installer/OtaInstaller.h"

// Application-level globals (HAL singletons - gpio, display, powerManager - are in their own .cpp files)
MappedInputManager mappedInput(gpio);
GfxRenderer renderer(display);
ActivityManager activityManager(renderer, mappedInput);

// Launcher state
bool sdCardMounted = false;

// UI Fonts
EpdFont ui10RegularFont(&ubuntu_10_regular);
EpdFont ui10BoldFont(&ubuntu_10_bold);
EpdFontFamily ui10FontFamily(&ui10RegularFont, &ui10BoldFont);

EpdFont ui12RegularFont(&ubuntu_12_regular);
EpdFont ui12BoldFont(&ubuntu_12_bold);
EpdFontFamily ui12FontFamily(&ui12RegularFont, &ui12BoldFont);

/*********************************************************************
** Function: setupFonts
** Register UI fonts with the renderer
**********************************************************************/
void setupFonts() {
  renderer.insertFont(UI_10_FONT_ID, ui10FontFamily);
  renderer.insertFont(UI_12_FONT_ID, ui12FontFamily);
  LOG_INF("MAIN", "Fonts registered");
}

/*********************************************************************
** Function: verifyPowerButtonDuration
** Verify power button press duration on wake-up from deep sleep
**********************************************************************/
void verifyPowerButtonDuration() {
  const auto start = millis();
  gpio.update();

  // Wait for button press (up to 1000ms)
  while (!gpio.isPressed(HalGPIO::BTN_POWER) && millis() - start < 1000) {
    delay(10);
    gpio.update();
  }

  // Check if held long enough (500ms)
  if (gpio.isPressed(HalGPIO::BTN_POWER)) {
    do {
      delay(10);
      gpio.update();
    } while (gpio.isPressed(HalGPIO::BTN_POWER) && gpio.getHeldTime() < 500);

    if (gpio.getHeldTime() < 500) {
      powerManager.startDeepSleep(gpio);
    }
  } else {
    powerManager.startDeepSleep(gpio);
  }
}

/*********************************************************************
** Function: waitForPowerRelease
**********************************************************************/
void waitForPowerRelease() {
  gpio.update();
  while (gpio.isPressed(HalGPIO::BTN_POWER)) {
    delay(50);
    gpio.update();
  }
}

/*********************************************************************
** Function: enterDeepSleep
**********************************************************************/
void enterDeepSleep() {
  renderer.clearScreen();
  renderer.drawText(UI_12_FONT_ID, 80, 200, "Shutting down...", true, EpdFontFamily::BOLD);
  renderer.displayBuffer(HalDisplay::FULL_REFRESH);
  delay(1000);

  display.deepSleep();
  LOG_INF("MAIN", "Entering deep sleep");
  powerManager.startDeepSleep(gpio);
}

/*********************************************************************
** Function: setup
**********************************************************************/
void setup() {
  HalSystem::begin();
  gpio.begin();
  powerManager.begin();

#ifdef ENABLE_SERIAL_LOG
  if (gpio.isUsbConnected()) {
    Serial.begin(115200);
    const unsigned long start = millis();
    while (!Serial && (millis() - start) < 500) {
      delay(10);
    }
  }
#endif

  LOG_INF("MAIN", "CrossLauncher v%s starting", CROSSLAUNCHER_VERSION);
  LOG_INF("MAIN", "Hardware: %s", gpio.deviceIsX3() ? "X3" : "X4");

  // Re-assert CrossLauncher (app0) as the permanent boot target every time we run.
  // This is the escape hatch: USB-flashing CrossLauncher once is enough to reclaim
  // the launcher even if a previous session switched OTA boot to app1 (installed FW).
  {
    const esp_partition_t* self = esp_ota_get_running_partition();
    if (self) {
      esp_err_t e = esp_ota_set_boot_partition(self);
      if (e == ESP_OK) {
        LOG_INF("MAIN", "Boot partition locked to CrossLauncher (app0)");
      } else {
        LOG_ERR("MAIN", "Could not lock boot partition: %s", esp_err_to_name(e));
      }
    }
  }

  // Handle wakeup reasons
  const auto wakeupReason = gpio.getWakeupReason();
  switch (wakeupReason) {
    case HalGPIO::WakeupReason::PowerButton:
      verifyPowerButtonDuration();
      break;
    case HalGPIO::WakeupReason::AfterUSBPower:
      powerManager.startDeepSleep(gpio);
      break;
    case HalGPIO::WakeupReason::AfterFlash:
    case HalGPIO::WakeupReason::Other:
    default:
      break;
  }

  // SD Card
  sdCardMounted = Storage.begin();
  if (!sdCardMounted) {
    LOG_ERR("MAIN", "SD card initialization failed");
  } else {
    LOG_INF("MAIN", "SD card mounted");
  }

  // Display, renderer, fonts
  display.begin();
  renderer.begin();
  setupFonts();
  activityManager.begin();
  LOG_INF("MAIN", "Display initialized");

  // Boot splash screen
  renderer.clearScreen();
  renderer.fillRect(0, 0, renderer.getScreenWidth(), 70, true);  // Black header
  renderer.drawText(UI_12_FONT_ID, 20, 15, "CrossLauncher", false, EpdFontFamily::BOLD);  // White on black
  renderer.drawText(UI_10_FONT_ID, 20, 42, "v" CROSSLAUNCHER_VERSION " - Xteink X4 Firmware Installer", false);
  renderer.drawText(UI_10_FONT_ID, 20, 100, "Initializing...", true);
  renderer.displayBuffer(HalDisplay::FULL_REFRESH);
  delay(1200);

  activityManager.goToMenu();
  waitForPowerRelease();
}

/*********************************************************************
** Function: loop
**********************************************************************/
void loop() {
  static unsigned long lastActivityTime = millis();

  gpio.update();

  if (gpio.wasAnyPressed() || gpio.wasAnyReleased()) {
    lastActivityTime = millis();
    powerManager.setPowerSaving(false);
  }

  // Long-press power -> deep sleep
  if (gpio.isPressed(HalGPIO::BTN_POWER) && gpio.getHeldTime() > 2000) {
    enterDeepSleep();
    return;
  }

  // Auto-sleep after 5 minutes
  if (millis() - lastActivityTime >= 300000UL) {
    LOG_INF("MAIN", "Auto-sleep triggered");
    enterDeepSleep();
    return;
  }

  activityManager.loop();

  if (millis() - lastActivityTime >= 60000UL) {
    powerManager.setPowerSaving(true);
    delay(50);
  } else {
    delay(10);
  }
}
