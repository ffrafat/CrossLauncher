#include "FlashActivity.h"
#include "../installer/SdInstaller.h"
#include <HalDisplay.h>
#include <Logging.h>
#include "fontIds.h"

// Static instance pointer for progress callback
static FlashActivity* activeFlash = nullptr;

void FlashActivity::onEnter() {
  Activity::onEnter();
  state = FlashState::Confirm;
  progress = 0;
  errorMessage = "";
  requestUpdate();
}

void FlashActivity::loop() {
  switch (state) {
    case FlashState::Confirm:
      if (mappedInput.wasPressed(MappedInputManager::Button::Confirm)) {
        startFlashing();
      }
      if (mappedInput.wasPressed(MappedInputManager::Button::Back)) {
        finish();
      }
      break;

    case FlashState::Success:
      if (mappedInput.wasPressed(MappedInputManager::Button::Confirm) ||
          mappedInput.wasPressed(MappedInputManager::Button::Back)) {
        // Go back to menu — don't auto-reboot.
        // User can reboot via long-press power or boot selector next time.
        finish();
      }
      break;

    case FlashState::Error:
      if (mappedInput.wasPressed(MappedInputManager::Button::Confirm) ||
          mappedInput.wasPressed(MappedInputManager::Button::Back)) {
        finish();
      }
      break;

    case FlashState::Flashing:
      // Flashing is synchronous — handled in startFlashing()
      break;
  }
}

void FlashActivity::startFlashing() {
  state = FlashState::Flashing;
  progress = 0;
  activeFlash = this;
  render();  // Draw progress screen immediately before blocking

  bool ok = SdInstaller::flashFirmware(filePath, progressCallback);

  activeFlash = nullptr;

  if (ok) {
    state = FlashState::Success;
    LOG_INF("FLASH", "Flash complete!");
  } else {
    state = FlashState::Error;
    errorMessage = "Flash failed - check SD/file";
    LOG_ERR("FLASH", "Flash failed!");
  }
  requestUpdate();
}

void FlashActivity::progressCallback(int pct) {
  if (activeFlash) {
    activeFlash->progress = pct;
    // Only refresh display every 5% to avoid slow e-paper updates dominating flash time
    if (pct % 5 == 0 || pct >= 99) {
      activeFlash->render();
    }
  }
}

void FlashActivity::render() {
  const auto screenWidth = renderer.getScreenWidth();
  const auto screenHeight = renderer.getScreenHeight();

  renderer.clearScreen();

  // Header
  renderer.fillRect(0, 0, screenWidth, 55, true);
  renderer.drawText(UI_12_FONT_ID, 16, 10, "Flash Firmware", false, EpdFontFamily::BOLD);

  // Extract filename from full path
  String fname = filePath;
  int lastSlash = fname.lastIndexOf('/');
  if (lastSlash >= 0) fname = fname.substring(lastSlash + 1);
  renderer.drawText(UI_10_FONT_ID, 16, 35, fname.c_str(), false);

  switch (state) {
    case FlashState::Confirm:
      renderer.drawText(UI_12_FONT_ID, 24, 100, "Ready to flash:", true, EpdFontFamily::BOLD);
      renderer.drawText(UI_12_FONT_ID, 24, 130, fname.c_str(), true);
      renderer.drawRect(16, 180, screenWidth - 32, 2, true);
      renderer.drawText(UI_10_FONT_ID, 24, 200, "CONFIRM  ->  Start flashing", true);
      renderer.drawText(UI_10_FONT_ID, 24, 225, "BACK     ->  Cancel", true);
      renderer.displayBuffer(HalDisplay::FULL_REFRESH);
      break;

    case FlashState::Flashing: {
      renderer.drawText(UI_12_FONT_ID, 24, 95, "Flashing...", true, EpdFontFamily::BOLD);
      renderer.drawText(UI_10_FONT_ID, 24, 128, "Do NOT power off the device!", true);

      // Progress bar outline
      const int barX = 20, barY = 180, barW = screenWidth - 40, barH = 26;
      renderer.drawRect(barX, barY, barW, barH, true);
      // Fill proportional to progress
      int filled = (barW - 4) * progress / 100;
      if (filled > 0) renderer.fillRect(barX + 2, barY + 2, filled, barH - 4, true);

      // Percentage label
      char pctStr[12];
      snprintf(pctStr, sizeof(pctStr), "%d%%", progress);
      renderer.drawCenteredText(UI_12_FONT_ID, barY + barH + 12, pctStr, true, EpdFontFamily::BOLD);

      renderer.displayBuffer(HalDisplay::FAST_REFRESH);
      break;
    }

    case FlashState::Success:
      renderer.drawText(UI_12_FONT_ID, 24, 100, "Flash Complete!", true, EpdFontFamily::BOLD);
      renderer.drawText(UI_10_FONT_ID, 24, 136, "Firmware installed successfully.", true);
      renderer.drawText(UI_10_FONT_ID, 24, 170, "Reboot to use boot selector", true);
      renderer.drawText(UI_10_FONT_ID, 24, 220, "CONFIRM / BACK  ->  Return to menu", true);
      renderer.displayBuffer(HalDisplay::FULL_REFRESH);
      break;

    case FlashState::Error:
      renderer.drawText(UI_12_FONT_ID, 24, 100, "Flash Failed!", true, EpdFontFamily::BOLD);
      renderer.drawText(UI_10_FONT_ID, 24, 136, errorMessage.c_str(), true);
      renderer.drawText(UI_10_FONT_ID, 24, 210, "CONFIRM / BACK  ->  Return", true);
      renderer.displayBuffer(HalDisplay::FULL_REFRESH);
      break;
  }
}
