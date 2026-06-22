#include "eventmonitor.h"

#include <initializer_list>

#include "debug.h"
#include "settings.h"

static bool already_constructed_ = false;
static EventMonitor* active_instance = NULL;

EventMonitor::EventMonitor(Settings& settings) : settings_(settings) {
  if (already_constructed_) {
    APP_LOG(APP_LOG_LEVEL_ERROR,
            "One instance of TapMonitor was already created before");
  }
  already_constructed_ = true;
  active_instance = this;
  current_tick_rate_ = TimeUnits(0);
  health_enabled_ = settings_.data().enHealth;
  settings_.Subscribe(this);
}

EventMonitor::~EventMonitor() {
  settings_.Unsubscribe(this);
  if (battery_subscribers_.size() > 0) {
    battery_state_service_unsubscribe();
  }
  if (bt_subscribers_.size() > 0) {
    connection_service_unsubscribe();
  }
#if defined(PBL_HEALTH)
  if (health_subscribers_.size() > 0 && health_enabled_) {
    health_service_events_unsubscribe();
  }
#endif
  if (current_tick_rate_ != 0) {
    tick_timer_service_unsubscribe();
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

void EventMonitor::Subscribe(HealthSubscriber* sub) {
#if defined(PBL_HEALTH)
  if (health_subscribers_.size() == 0 && health_enabled_) {
    HealthInit();
  }
  health_subscribers_.push_back(sub);
#endif
}

void EventMonitor::Unsubscribe(HealthSubscriber* sub) {
#if defined(PBL_HEALTH)
  health_subscribers_.del(sub);
  if (health_subscribers_.size() == 0) {
    HealthDeinit();
  }
#endif
}

void EventMonitor::HealthInit() {
#if defined(PBL_HEALTH)
  if (!health_service_events_subscribe(EventMonitor::HealthCallback, this)) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Health not available!");
    // TODO: retries?
  } else {
    // Not sure why this was added.
    health_service_set_heart_rate_sample_period(0);

    health_metrics_.heart_rate =
        health_service_peek_current_value(HealthMetricHeartRateBPM);
    health_metrics_.heart_rate_change_direction = HealthMetrics::NoChange;
    health_metrics_.steps_today =
        health_service_sum_today(HealthMetricStepCount);
  }
#endif
}

void EventMonitor::HealthDeinit() {
#if defined(PBL_HEALTH)
  if (!health_service_events_unsubscribe()) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "health_service_events_unsubscribe failed");
  }
  // Clear the data so we don't accidentally use stale values.
  health_metrics_ = {};
#endif
}

void EventMonitor::SettingsChanged() {
#if defined(PBL_HEALTH)
  if (health_enabled_ == settings_.data().enHealth) return;

  health_enabled_ = settings_.data().enHealth;

  if (health_enabled_ && health_subscribers_.size() > 0) {
    HealthInit();
  }
  if (!health_enabled_ && health_subscribers_.size() > 0) {
    HealthDeinit();
  }
#endif
}

void EventMonitor::NotifyHealth(HealthEventType event) {
#if defined(PBL_HEALTH)
  DEBUG_LOG("update_health : %d", event);

  auto old = health_metrics_;

  if (event == HealthEventSignificantUpdate ||
      event == HealthEventHeartRateUpdate) {
    health_metrics_.heart_rate =
        health_service_peek_current_value(HealthMetricHeartRateBPM);
    health_metrics_.heart_rate_change_direction = HealthMetrics::NoChange;
    if (old.heart_rate < health_metrics_.heart_rate) {
      health_metrics_.heart_rate_change_direction = HealthMetrics::Increasing;
    } else if (old.heart_rate > health_metrics_.heart_rate) {
      health_metrics_.heart_rate_change_direction = HealthMetrics::Decreasing;
    }
  }

  if (event == HealthEventSignificantUpdate ||
      event == HealthEventMovementUpdate) {
    health_metrics_.steps_today =
        health_service_sum_today(HealthMetricStepCount);
  }

  if (health_metrics_ == old) {
    return;
  }

  for (auto sub : health_subscribers_) {
    sub->HealthMetricsChanged(health_metrics_);
  }
#endif
}

void EventMonitor::HealthCallback(HealthEventType event, void* p) {
#if defined(PBL_HEALTH)
  if (p != NULL) {
    auto em = reinterpret_cast<EventMonitor*>(p);
    em->NotifyHealth(event);
  }
#endif
}

void EventMonitor::Subscribe(TimeSubscriber* sub, TimeUnits units) {
  time_subscribers_.push_back({sub, units});
  UpdateTickSubscription();

  // Emulate behaviour of tick_timer_service_subscribe().
  sub->TimeTick(GetTime(), TimeUnits(0));
}

void EventMonitor::Unsubscribe(TimeSubscriber* sub) {
  for (int i = time_subscribers_.size() - 1; i >= 0; i--) {
    if (time_subscribers_[i].subscriber == sub) {
      time_subscribers_.del(time_subscribers_[i]);
    }
  }
  UpdateTickSubscription();
}

void EventMonitor::TickCallback(struct tm* t, TimeUnits units) {
  if (active_instance != NULL) {
#ifdef FIXED_TIME
    const time_t tmp = FIXED_TIME;
    t = localtime(&tmp);
#endif
    active_instance->NotifyTime(t, units);
  }
}

void EventMonitor::NotifyTime(struct tm* t, TimeUnits units) {
  DEBUG_LOG("Time Tick[0x%x] - heap used %d, heap free %d", int(units),
            (int)heap_bytes_used(), (int)heap_bytes_free());
  for (const auto& sub : time_subscribers_) {
    if ((sub.units & units) != 0) {
      sub.subscriber->TimeTick(t, units);
    }
  }
}

TimeUnits EventMonitor::SmallestRequiredTimeUnit() {
  auto all = TimeUnits(0);
  for (const auto& sub : time_subscribers_) {
    all |= sub.units;
  }
  if (all == 0) return TimeUnits(0);

  for (auto unit :
       {SECOND_UNIT, MINUTE_UNIT, HOUR_UNIT, DAY_UNIT, MONTH_UNIT, YEAR_UNIT}) {
    if ((all & unit) != 0) {
      return unit;
    }
  }
  return TimeUnits(0);
}

void EventMonitor::UpdateTickSubscription() {
  auto required = SmallestRequiredTimeUnit();
  if (current_tick_rate_ != required) {
    if (required == 0) {
      tick_timer_service_unsubscribe();
    } else {
      tick_timer_service_subscribe(required, EventMonitor::TickCallback);
    }
    current_tick_rate_ = required;
  }
}

struct tm* EventMonitor::GetTime() const {
  time_t temp = time(NULL);
#ifdef FIXED_TIME
  temp = FIXED_TIME;
#endif

  return localtime(&temp);
}
