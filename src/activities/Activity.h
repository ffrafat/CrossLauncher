#pragma once
#include <Logging.h>

#include <cassert>
#include <memory>
#include <string>
#include <utility>

#include "ActivityManager.h"
#include "GfxRenderer.h"
#include "MappedInputManager.h"

class Activity {
  friend class ActivityManager;

protected:
  std::string name;
  GfxRenderer& renderer;
  MappedInputManager& mappedInput;

public:
  explicit Activity(std::string name, GfxRenderer& renderer, MappedInputManager& mappedInput)
      : name(std::move(name)), renderer(renderer), mappedInput(mappedInput) {}
  virtual ~Activity() = default;
  
  virtual void onEnter() {}
  virtual void onExit() {}
  virtual void loop() {}
  virtual void render() {}
  
  virtual bool skipLoopDelay() { return false; }
  virtual bool preventAutoSleep() { return false; }

  // Start a new activity
  void startActivity(std::unique_ptr<Activity>&& activity);
  
  // Finish this activity and return to previous
  void finish();
  
  // Request screen update
  void requestUpdate();
};
