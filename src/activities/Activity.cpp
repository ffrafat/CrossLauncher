#include "Activity.h"
#include "ActivityManager.h"

extern ActivityManager activityManager;

void Activity::startActivity(std::unique_ptr<Activity>&& activity) {
  activityManager.pushActivity(std::move(activity));
}

void Activity::finish() {
  activityManager.popActivity();
}

void Activity::requestUpdate() {
  activityManager.requestUpdate();
}
