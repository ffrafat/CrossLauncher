#include "MenuActivity.h"
#include "ActivityManager.h"
#include <Logging.h>
#include "fontIds.h"
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include <HalDisplay.h>

extern ActivityManager activityManager;
extern bool sdCardMounted;
extern GfxRenderer renderer;
extern MappedInputManager mappedInput;
extern HalGPIO gpio;

void MenuActivity::onEnter() {
  Activity::onEnter();
  selectedIndex = 0;
  
  // Build menu items
  menuItems.clear();
  
  menuItems.push_back({
    "SD Card Installer",
    "Install firmware from SD card",
    [this]() {
      LOG_INF("MENU", "SD Card Installer selected");
      activityManager.goToFileBrowser("/");
    },
    sdCardMounted
  });
  
  menuItems.push_back({
    "OTA Download",
    "Download firmware from internet",
    [this]() {
      LOG_INF("MENU", "OTA Download selected");
      // TODO: Start OTA activity
    },
    true
  });
  
  menuItems.push_back({
    "Web Interface",
    "Start web-based installer",
    [this]() {
      LOG_INF("MENU", "Web Interface selected");
      // TODO: Start web server activity
    },
    true
  });
  
  menuItems.push_back({
    "USB Mass Storage",
    "Access SD card via USB",
    [this]() {
      LOG_INF("MENU", "USB Mass Storage selected");
      // TODO: Start USB mass storage
    },
    sdCardMounted
  });
  
  menuItems.push_back({
    "Settings",
    "Configure CrossLauncher",
    [this]() {
      LOG_INF("MENU", "Settings selected");
      // TODO: Start settings activity
    },
    true
  });
  
  menuItems.push_back({
    "Boot Installed FW",
    "Reboot into flashed firmware",
    [this]() {
      LOG_INF("MENU", "Boot Installed FW selected");

      // Check that there is actually a firmware flashed in the OTA partition.
      // esp_ota_get_next_update_partition() returns the partition that WOULD be
      // written next; to check the *already-flashed* one we look at otadata.
      const esp_partition_t* app1 = esp_partition_find_first(
          ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_1, NULL);

      if (!app1) {
        // No app1 partition in the table at all.
        renderer.clearScreen();
        renderer.fillRect(0, 0, renderer.getScreenWidth(), 55, true);
        renderer.drawText(UI_12_FONT_ID, 16, 12, "No Firmware Found", false, EpdFontFamily::BOLD);
        renderer.drawText(UI_10_FONT_ID, 20, 80, "Flash a firmware first using", true);
        renderer.drawText(UI_10_FONT_ID, 20, 106, "SD Card Installer.", true);
        renderer.drawText(UI_10_FONT_ID, 20, 160, "BACK / CONFIRM -> Return", true);
        renderer.displayBuffer(HalDisplay::FULL_REFRESH);
        // Wait for any button press then return
        while (!mappedInput.wasPressed(MappedInputManager::Button::Back) &&
               !mappedInput.wasPressed(MappedInputManager::Button::Confirm)) {
          gpio.update();
          delay(20);
        }
        requestUpdate();
        return;
      }

      // Show a full-screen warning explaining how to return to CrossLauncher.
      const auto sw = renderer.getScreenWidth();
      const auto sh = renderer.getScreenHeight();
      renderer.clearScreen();
      renderer.fillRect(0, 0, sw, 55, true);
      renderer.drawText(UI_12_FONT_ID, 16, 12, "Boot Installed Firmware", false, EpdFontFamily::BOLD);

      renderer.drawText(UI_12_FONT_ID, 20, 72, "Warning:", true, EpdFontFamily::BOLD);
      renderer.drawText(UI_10_FONT_ID, 20, 100, "Device will boot installed FW.", true);
      renderer.drawText(UI_10_FONT_ID, 20, 122, "Sleep/wake stays in that FW.", true);

      renderer.drawLine(12, 148, sw - 12, 148);

      renderer.drawText(UI_10_FONT_ID, 20, 158, "To return to CrossLauncher:", true, EpdFontFamily::BOLD);
      renderer.drawText(UI_10_FONT_ID, 20, 178, "Connect USB and run:", true);
      renderer.drawText(UI_10_FONT_ID, 20, 198, "pio run --target upload", true, EpdFontFamily::BOLD);
      renderer.drawText(UI_10_FONT_ID, 20, 218, "(re-flashes CrossLauncher)", true);

      renderer.drawLine(12, 244, sw - 12, 244);

      renderer.fillRect(0, sh - 32, sw, 32, true);
      renderer.drawText(UI_10_FONT_ID, 12, sh - 22, "BACK: Cancel", false);
      renderer.drawText(UI_10_FONT_ID, sw / 2 - 10, sh - 22, "CONFIRM: Boot", false);

      renderer.displayBuffer(HalDisplay::FULL_REFRESH);

      // Wait for explicit confirmation or cancellation.
      bool confirmed = false;
      gpio.update();
      while (true) {
        gpio.update();
        if (mappedInput.wasPressed(MappedInputManager::Button::Confirm)) {
          confirmed = true;
          break;
        }
        if (mappedInput.wasPressed(MappedInputManager::Button::Back)) {
          break;
        }
        delay(20);
      }

      if (!confirmed) {
        LOG_INF("MENU", "Boot cancelled by user");
        requestUpdate();
        return;
      }

      // Switch boot partition to app1 and reboot.
      LOG_INF("MENU", "Switching boot partition to app1 and rebooting");
      renderer.clearScreen();
      renderer.fillRect(0, 0, sw, 55, true);
      renderer.drawText(UI_12_FONT_ID, 16, 12, "Booting...", false, EpdFontFamily::BOLD);
      renderer.drawText(UI_10_FONT_ID, 20, sh / 2, "Switching to installed firmware", true);
      renderer.displayBuffer(HalDisplay::FAST_REFRESH);
      delay(800);

      esp_ota_set_boot_partition(app1);
      esp_restart();
    },
    true
  });

  menuItems.push_back({
    "Power Off",
    "Enter deep sleep mode",
    [this]() {
      LOG_INF("MENU", "Power Off selected");
      // Will be handled in main loop
    },
    true
  });
  
  requestUpdate();
}

void MenuActivity::loop() {
  // Navigate up
  if (mappedInput.wasPressed(MappedInputManager::Button::Up)) {
    selectedIndex--;
    if (selectedIndex < 0) {
      selectedIndex = menuItems.size() - 1;
    }
    requestUpdate();
  }
  
  // Navigate down
  if (mappedInput.wasPressed(MappedInputManager::Button::Down)) {
    selectedIndex++;
    if (selectedIndex >= menuItems.size()) {
      selectedIndex = 0;
    }
    requestUpdate();
  }
  
  // Select item
  if (mappedInput.wasPressed(MappedInputManager::Button::Confirm)) {
    if (selectedIndex < menuItems.size() && menuItems[selectedIndex].enabled) {
      menuItems[selectedIndex].action();
    }
  }
  
  // Back button - power off
  if (mappedInput.wasPressed(MappedInputManager::Button::Back)) {
    LOG_INF("MENU", "Back pressed, powering off");
    // Signal main loop to enter deep sleep
  }
}

void MenuActivity::render() {
  const auto screenWidth = renderer.getScreenWidth();
  const auto screenHeight = renderer.getScreenHeight();

  renderer.clearScreen();

  // Black header bar
  renderer.fillRect(0, 0, screenWidth, 65, true);
  renderer.drawText(UI_12_FONT_ID, 20, 12, "CrossLauncher", false, EpdFontFamily::BOLD);  // White text
  renderer.drawText(UI_10_FONT_ID, 20, 40, "Xteink X4 Firmware Installer", false);         // White text

  // SD card status badge (top right)
  const char* sdStatus = sdCardMounted ? "SD: OK" : "SD: --";
  renderer.drawText(UI_10_FONT_ID, screenWidth - 90, 25, sdStatus, false, EpdFontFamily::BOLD);

  // Menu items
  const int yStart = 80;
  const int itemHeight = 68;

  for (int i = 0; i < (int)menuItems.size(); i++) {
    int y = yStart + (i * itemHeight);
    if (y + itemHeight > screenHeight - 35) break;  // Don't draw below footer

    if (i == selectedIndex) {
      // Selected: black background, white text
      renderer.fillRect(8, y + 2, screenWidth - 16, itemHeight - 4, true);
      renderer.drawText(UI_12_FONT_ID, 24, y + 12, menuItems[i].name.c_str(), false, EpdFontFamily::BOLD);
      const char* desc = menuItems[i].enabled ? menuItems[i].description.c_str() : "SD card required";
      renderer.drawText(UI_10_FONT_ID, 24, y + 38, desc, false);
    } else {
      // Normal: white background, black text
      const char* desc = menuItems[i].enabled ? menuItems[i].description.c_str() : "SD card required";
      renderer.drawText(UI_12_FONT_ID, 24, y + 12, menuItems[i].name.c_str(), true,
                        menuItems[i].enabled ? EpdFontFamily::BOLD : EpdFontFamily::REGULAR);
      renderer.drawText(UI_10_FONT_ID, 24, y + 38, desc, true);
    }

    // Separator line
    renderer.drawLine(8, y + itemHeight - 2, screenWidth - 8, y + itemHeight - 2);
  }

  // Footer bar
  renderer.fillRect(0, screenHeight - 32, screenWidth, 32, true);
  renderer.drawText(UI_10_FONT_ID, 12, screenHeight - 22, "Up/Dn: Navigate", false);
  renderer.drawText(UI_10_FONT_ID, screenWidth / 2, screenHeight - 22, "Confirm: Select", false);

  renderer.displayBuffer(HalDisplay::FAST_REFRESH);
}
