#pragma once
#include <vector>
#include <string>
#include <functional>

#include "Activity.h"

struct MenuItem {
  std::string name;
  std::string description;
  std::function<void()> action;
  bool enabled;
};

class MenuActivity final : public Activity {
  int selectedIndex = 0;
  std::vector<MenuItem> menuItems;
  
  void drawMenu();
  void drawSelectedItem();
  void handleInput();
  
public:
  explicit MenuActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
      : Activity("Menu", renderer, mappedInput) {}
  
  void onEnter() override;
  void loop() override;
  void render() override;
};
