#include "eventmonitor.h"

#include "debug.h"

static bool already_constructed_ = false;
static EventMonitor* active_instance = NULL;

EventMonitor::EventMonitor() {
  if (already_constructed_) {
    APP_LOG(APP_LOG_LEVEL_ERROR,
            "One instance of TapMonitor was already created before");
  }
  already_constructed_ = true;
  active_instance = this;
}

EventMonitor::~EventMonitor() {
  if (battery_subscribers_.size() > 0) {
    battery_state_service_unsubscribe();
  }
  if (bt_subscribers_.size() > 0) {
    connection_service_unsubscribe();
  }
}

void EventMonitor::Subscribe(BatterySubscriber* sub) {
  if (battery_subscribers_.size() == 0) {
    battery_state_service_subscribe(EventMonitor::BatteryCallback);
    battery_state_ = battery_state_service_peek();
  }
  battery_subscribers_.push_back(sub);
  sub->BatteryStateChanged(battery_state_);
}

void EventMonitor::Unsubscribe(BatterySubscriber* sub) {
  battery_subscribers_.del(sub);
  if (battery_subscribers_.size() == 0) {
    battery_state_service_unsubscribe();
  }
}

void EventMonitor::NotifyBattery(BatteryChargeState new_state) {
  DEBUG_LOG("Battery state changed: plugged: %d, charge: %d, state: %d",
            new_state.is_plugged, new_state.is_charging,
            new_state.charge_percent);

  auto old_state = battery_state_;
  battery_state_ = BatteryState(new_state);

  if (battery_state_ == old_state) {
    return;
  }

  for (auto sub : battery_subscribers_) {
    sub->BatteryStateChanged(battery_state_);
  }
}

void EventMonitor::BatteryCallback(BatteryChargeState s) {
  if (active_instance != NULL) {
    active_instance->NotifyBattery(s);
  }
}

void EventMonitor::Subscribe(BTConnSubscriber* sub) {
  if (bt_subscribers_.size() == 0) {
    ConnectionHandlers handlers = {};
    handlers.pebble_app_connection_handler = EventMonitor::BTCallback;
    connection_service_subscribe(handlers);
  }
  bt_subscribers_.push_back(sub);
}

void EventMonitor::Unsubscribe(BTConnSubscriber* sub) {
  bt_subscribers_.del(sub);
  if (bt_subscribers_.size() == 0) {
    connection_service_unsubscribe();
  }
}

void EventMonitor::NotifyBT(bool connected) {
  DEBUG_LOG("bluetooth: connected=%d", connected);
  for (auto sub : bt_subscribers_) {
    sub->BTConnStateChanged(connected);
  }
}

void EventMonitor::BTCallback(bool v) {
  if (active_instance != NULL) {
    active_instance->NotifyBT(v);
  }
}
