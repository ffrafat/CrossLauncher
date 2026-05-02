#include "MenuActivity.h"
#include "ActivityManager.h"
#include <Logging.h>
#include "fontIds.h"
#include <esp_ota_ops.h>
#include <HalDisplay.h>

extern ActivityManager activityManager;
extern bool sdCardMounted;
extern GfxRenderer renderer;
extern MappedInputManager mappedInput;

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
      LOG_INF("MENU", "Booting installed firmware");
      const esp_partition_t* partition = esp_ota_get_next_update_partition(NULL);
      if (partition) {
        renderer.clearScreen();
        renderer.fillRect(0, 0, renderer.getScreenWidth(), 55, true);
        renderer.drawText(UI_12_FONT_ID, 20, 12, "Boot Installed Firmware", false, EpdFontFamily::BOLD);
        renderer.drawText(UI_12_FONT_ID, 30, renderer.getScreenHeight() / 2 - 10,
                         "Booting...", true, EpdFontFamily::BOLD);
        renderer.displayBuffer(HalDisplay::FULL_REFRESH);
        delay(1500);
        esp_ota_set_boot_partition(partition);
        esp_restart();
      } else {
        LOG_ERR("MENU", "No installed firmware partition found");
      }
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
