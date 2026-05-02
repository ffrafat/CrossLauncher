#include "FileBrowserActivity.h"
#include "FlashActivity.h"
#include <HalDisplay.h>
#include <Logging.h>
#include "fontIds.h"
#include <algorithm>

void FileBrowserActivity::onEnter() {
  Activity::onEnter();
  loadDirectory();
  requestUpdate();
}

void FileBrowserActivity::loadDirectory() {
  // Get all items, then filter to directories + .bin files
  entries = SdInstaller::listFiles(currentPath, "");
  entries.erase(
    std::remove_if(entries.begin(), entries.end(), [](const FileInfo& f) {
      return !f.isDirectory && !String(f.name.c_str()).endsWith(".bin");
    }),
    entries.end());

  // Sort: directories first, then files
  std::stable_sort(entries.begin(), entries.end(), [](const FileInfo& a, const FileInfo& b) {
    if (a.isDirectory != b.isDirectory) return a.isDirectory > b.isDirectory;
    return a.name < b.name;
  });

  selectedIndex = 0;
  scrollOffset = 0;
  LOG_INF("BROWSER", "Loaded %d items in %s", entries.size(), currentPath.c_str());
}

void FileBrowserActivity::loop() {
  if (mappedInput.wasPressed(MappedInputManager::Button::Up)) {
    if (selectedIndex > 0) {
      selectedIndex--;
      if (selectedIndex < scrollOffset) scrollOffset--;
    }
    requestUpdate();
  }

  if (mappedInput.wasPressed(MappedInputManager::Button::Down)) {
    if (selectedIndex < (int)entries.size() - 1) {
      selectedIndex++;
      if (selectedIndex >= scrollOffset + VISIBLE_ITEMS) scrollOffset++;
    }
    requestUpdate();
  }

  if (mappedInput.wasPressed(MappedInputManager::Button::Confirm)) {
    navigateInto();
  }

  if (mappedInput.wasPressed(MappedInputManager::Button::Back)) {
    navigateUp();
  }
}

void FileBrowserActivity::navigateInto() {
  if (entries.empty()) return;

  const FileInfo& selected = entries[selectedIndex];
  if (selected.isDirectory) {
    currentPath = selected.path.c_str();
    loadDirectory();
    requestUpdate();
  } else {
    // Launch FlashActivity for the selected .bin
    startActivity(std::make_unique<FlashActivity>(renderer, mappedInput, selected.path.c_str()));
  }
}

void FileBrowserActivity::navigateUp() {
  if (currentPath == "/" || currentPath == "") {
    finish();
    return;
  }
  int lastSlash = currentPath.lastIndexOf('/');
  if (lastSlash <= 0) {
    currentPath = "/";
  } else {
    currentPath = currentPath.substring(0, lastSlash);
  }
  loadDirectory();
  requestUpdate();
}

void FileBrowserActivity::render() {
  const auto screenWidth = renderer.getScreenWidth();
  const auto screenHeight = renderer.getScreenHeight();

  renderer.clearScreen();

  // Header bar
  renderer.fillRect(0, 0, screenWidth, 55, true);
  renderer.drawText(UI_12_FONT_ID, 16, 10, "SD Card Browser", false, EpdFontFamily::BOLD);

  // Truncate path if too long
  String displayPath = currentPath.length() > 28
    ? "..." + currentPath.substring(currentPath.length() - 25)
    : currentPath;
  renderer.drawText(UI_10_FONT_ID, 16, 35, displayPath.c_str(), false);

  // Scroll count (top right)
  if ((int)entries.size() > VISIBLE_ITEMS) {
    char scrollStr[20];
    snprintf(scrollStr, sizeof(scrollStr), "%d/%d", selectedIndex + 1, (int)entries.size());
    renderer.drawText(UI_10_FONT_ID, screenWidth - 60, 35, scrollStr, false);
  }

  if (entries.empty()) {
    renderer.drawText(UI_12_FONT_ID, 30, 160, "No .bin files found", true);
    renderer.drawText(UI_10_FONT_ID, 30, 192, "Place .bin files on SD card", true);
    renderer.drawText(UI_10_FONT_ID, 30, 215, "Press BACK to return", true);
  } else {
    const int yStart = 68;
    const int itemHeight = 54;

    for (int i = 0; i < VISIBLE_ITEMS && (scrollOffset + i) < (int)entries.size(); i++) {
      int idx = scrollOffset + i;
      int y = yStart + i * itemHeight;
      const FileInfo& entry = entries[idx];

      if (idx == selectedIndex) {
        // Highlighted row: black bg, white text
        renderer.fillRect(6, y + 1, screenWidth - 12, itemHeight - 2, true);
        renderer.drawText(UI_12_FONT_ID, 22, y + 8, entry.name.c_str(), false, EpdFontFamily::BOLD);
        if (entry.isDirectory) {
          renderer.drawText(UI_10_FONT_ID, 22, y + 33, "[Folder]", false);
        } else {
          char sizeStr[32];
          snprintf(sizeStr, sizeof(sizeStr), "%.1f KB", entry.size / 1024.0f);
          renderer.drawText(UI_10_FONT_ID, 22, y + 33, sizeStr, false);
        }
      } else {
        // Normal row: white bg, black text
        renderer.drawText(UI_12_FONT_ID, 22, y + 8, entry.name.c_str(), true, EpdFontFamily::BOLD);
        if (entry.isDirectory) {
          renderer.drawText(UI_10_FONT_ID, 22, y + 33, "[Folder]", true);
        } else {
          char sizeStr[32];
          snprintf(sizeStr, sizeof(sizeStr), "%.1f KB", entry.size / 1024.0f);
          renderer.drawText(UI_10_FONT_ID, 22, y + 33, sizeStr, true);
        }
      }

      // Row separator
      renderer.drawLine(6, y + itemHeight - 1, screenWidth - 6, y + itemHeight - 1);
    }
  }

  // Footer bar
  renderer.fillRect(0, screenHeight - 30, screenWidth, 30, true);
  renderer.drawText(UI_10_FONT_ID, 10, screenHeight - 21, "Back: Up dir", false);
  renderer.drawText(UI_10_FONT_ID, screenWidth / 2 - 40, screenHeight - 21, "Confirm: Open/Flash", false);

  renderer.displayBuffer(HalDisplay::FAST_REFRESH);
}
