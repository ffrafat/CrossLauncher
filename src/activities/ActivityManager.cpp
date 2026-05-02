#include "ActivityManager.h"
#include "Activity.h"
#include "MenuActivity.h"
#include "FileBrowserActivity.h"
#include "FlashActivity.h"
#include <Logging.h>

// activityManager is defined in main.cpp

void ActivityManager::begin() {
  // Initialize the activity manager
  updateRequested = false;
}

void ActivityManager::loop() {
  if (currentActivity) {
    // Handle button input
    currentActivity->loop();
    
    // Render if update requested
    if (updateRequested) {
      currentActivity->render();
      updateRequested = false;
    }
  }
}

void ActivityManager::replaceActivity(std::unique_ptr<Activity>&& newActivity) {
  if (currentActivity) {
    currentActivity->onExit();
  }
  currentActivity = std::move(newActivity);
  currentActivity->onEnter();
  updateRequested = true;
}

void ActivityManager::pushActivity(std::unique_ptr<Activity>&& activity) {
  if (currentActivity) {
    currentActivity->onExit();
    activityStack.push_back(std::move(currentActivity));
  }
  currentActivity = std::move(activity);
  currentActivity->onEnter();
  updateRequested = true;
}

void ActivityManager::popActivity() {
  if (currentActivity) {
    currentActivity->onExit();
    currentActivity.reset();
  }
  
  if (!activityStack.empty()) {
    currentActivity = std::move(activityStack.back());
    activityStack.pop_back();
    currentActivity->onEnter();
    updateRequested = true;
  } else {
    // No activities left, go to menu
    goToMenu();
  }
}

void ActivityManager::goToMenu() {
  replaceActivity(std::make_unique<MenuActivity>(renderer, mappedInput));
}

void ActivityManager::goToFileBrowser(const String& path) {
  pushActivity(std::make_unique<FileBrowserActivity>(renderer, mappedInput, path));
}

void ActivityManager::goToFlash(const String& filePath) {
  pushActivity(std::make_unique<FlashActivity>(renderer, mappedInput, filePath));
}

void ActivityManager::goToSettings() {
  // TODO: Implement
  LOG_ERR("ACTMGR", "goToSettings not implemented yet");
}

bool ActivityManager::preventAutoSleep() const {
  return currentActivity ? currentActivity->preventAutoSleep() : false;
}

bool ActivityManager::skipLoopDelay() const {
  return currentActivity ? currentActivity->skipLoopDelay() : false;
}

void ActivityManager::requestUpdate() {
  updateRequested = true;
}
