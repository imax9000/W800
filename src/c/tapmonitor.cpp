#include "tapmonitor.h"

#include "settings.h"
#include "vibes.h"

static bool already_constructed_ = false;
static TapMonitor* active_instance = NULL;

TapMonitor::TapMonitor(Settings& settings, Vibes& vibes)
    : settings_(settings), vibes_(vibes) {
  if (already_constructed_) {
    APP_LOG(APP_LOG_LEVEL_ERROR,
            "One instance of TapMonitor was already created before");
  }
  accel_tap_service_subscribe(TapMonitor::TapCallback);
  already_constructed_ = true;
  active_instance = this;
}

TapMonitor::~TapMonitor() {
  active_instance = NULL;
  accel_tap_service_unsubscribe();
}

void TapMonitor::Subscribe(Subscriber* sub) { subscribers_.push_back(sub); }

void TapMonitor::Unsubscribe(Subscriber* sub) { subscribers_.del(sub); }

void TapMonitor::TapCallback(AccelAxisType axis, int32_t direction) {
  if (active_instance != NULL) {
    active_instance->HandleTap(axis, direction);
  }
}

void TapMonitor::HandleTap(AccelAxisType axis, int32_t direction) {
  if (settings_.data().tapDuration <= 0) {
    return;
  }
  if (vibes_.InvokedRecently()) {
    return;
  }

  if (timer_ != NULL) {
    // There was a tap recently, so ignore this one.
    return;
  }
  NotifySubscribers(true);
  timer_ = app_timer_register(settings_.data().tapDuration * 1000,
                              TapMonitor::HandleTimeout, this);
}

void TapMonitor::HandleTimeout(void* p) {
  if (p != NULL) {
    auto tm = reinterpret_cast<TapMonitor*>(p);
    tm->timer_ = NULL;
    tm->NotifySubscribers(false);
  }
}

void TapMonitor::NotifySubscribers(bool state) {
  for (const auto& sub : subscribers_) {
    sub->TapStateChanged(state);
  }
}
