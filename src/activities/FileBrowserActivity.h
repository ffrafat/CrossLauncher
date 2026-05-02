#pragma once
#include <vector>
#include <string>
#include "Activity.h"
#include "../installer/SdInstaller.h"

class FileBrowserActivity final : public Activity {
  String currentPath;
  std::vector<FileInfo> entries;
  int selectedIndex = 0;
  int scrollOffset = 0;
  static const int VISIBLE_ITEMS = 5;

  void loadDirectory();
  void navigateInto();
  void navigateUp();

public:
  explicit FileBrowserActivity(GfxRenderer& renderer, MappedInputManager& mappedInput,
                               const String& path = "/")
      : Activity("FileBrowser", renderer, mappedInput), currentPath(path) {}

  void onEnter() override;
  void loop() override;
  void render() override;
};
