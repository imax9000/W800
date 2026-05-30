#include "tapmonitor.h"

#include "settings.h"
#include "vibes.h"

TapMonitor TapMonitor::instance_;

TapMonitor& TapMonitor::GetInstance() { return instance_; }

TapMonitor::TapMonitor() { accel_tap_service_subscribe(TapMonitor::HandleTap); }

void TapMonitor::Subscribe(Subscriber* sub) { subscribers_.push_back(sub); }

void TapMonitor::Unsubscribe(Subscriber* sub) { subscribers_.del(sub); }

void TapMonitor::HandleTap(AccelAxisType axis, int32_t direction) {
  if (conf.tapDuration <= 0) {
    return;
  }
  if (Vibes::GetInstance().InvokedRecently()) {
    return;
  }

  auto& tm = GetInstance();
  if (tm.timer_ != NULL) {
    // There was a tap recently, so ignore this one.
    return;
  }
  tm.NotifySubscribers(true);
  tm.timer_ = app_timer_register(conf.tapDuration * 1000,
                                 TapMonitor::HandleTimeout, NULL);
}

void TapMonitor::HandleTimeout(void*) {
  auto& tm = GetInstance();
  tm.timer_ = NULL;
  tm.NotifySubscribers(false);
}

void TapMonitor::NotifySubscribers(bool state) {
  for (const auto& sub : subscribers_) {
    sub->TapStateChanged(state);
  }
}
