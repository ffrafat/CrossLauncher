#pragma once
#include <Arduino.h>
#include <string>
#include "Activity.h"

enum class FlashState {
  Confirm,
  Flashing,
  Success,
  Error
};

class FlashActivity final : public Activity {
  String filePath;
  FlashState state = FlashState::Confirm;
  int progress = 0;
  String errorMessage;

  void startFlashing();
  static void progressCallback(int pct);

public:
  explicit FlashActivity(GfxRenderer& renderer, MappedInputManager& mappedInput,
                         const String& filePath)
      : Activity("Flash", renderer, mappedInput), filePath(filePath) {}

  void onEnter() override;
  void loop() override;
  void render() override;

  bool preventAutoSleep() override { return state == FlashState::Flashing; }
  bool skipLoopDelay() override { return state == FlashState::Flashing; }
};
