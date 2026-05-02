#pragma once

#include <memory>
#include <vector>

#include "GfxRenderer.h"
#include "MappedInputManager.h"

class Activity;

class ActivityManager {
protected:
  GfxRenderer& renderer;
  MappedInputManager& mappedInput;
  std::vector<std::unique_ptr<Activity>> activityStack;
  std::unique_ptr<Activity> currentActivity;
  
  bool updateRequested = false;

public:
  explicit ActivityManager(GfxRenderer& renderer, MappedInputManager& mappedInput)
      : renderer(renderer), mappedInput(mappedInput) {}
  
  void begin();
  void loop();
  
  // Replace current activity
  void replaceActivity(std::unique_ptr<Activity>&& newActivity);
  
  // Push activity to stack
  void pushActivity(std::unique_ptr<Activity>&& activity);
  
  // Pop current activity and return to previous
  void popActivity();
  
  // Convenience methods
  void goToMenu();
  void goToFileBrowser(const String& path = "/");
  void goToFlash(const String& filePath);
  void goToSettings();
  
  bool preventAutoSleep() const;
  bool skipLoopDelay() const;
  
  void requestUpdate();
  
  Activity* getCurrentActivity() { return currentActivity.get(); }
};

extern ActivityManager activityManager;
