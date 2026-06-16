#pragma once

#include "pebble.h"
#include "vector.h"

struct BatteryState {
  enum BatteryStatus : uint8_t {
    Discharging,
    Charging,
    PluggedIn,  // i.e., fully charged
  };

  BatteryStatus status;
  uint8_t level;  // 0 to 10

  BatteryState() {}
  BatteryState(const BatteryChargeState &s) {
    level = s.charge_percent / 10;
    status = Discharging;
    if (s.is_charging) status = Charging;
    if (s.is_plugged && !s.is_charging) status = PluggedIn;
  }
  bool operator==(const BatteryState &other) const {
    return status == other.status && level == other.level;
  }
  bool operator!=(const BatteryState &other) const {
    return !operator==(other);
  }
};

struct HealthMetrics {
  enum ChangeDirection : uint8_t {
    NoChange,
    Increasing,
    Decreasing,
  };

  HealthValue
      heart_rate : 24;  // Pack this into 4 bytes together with the next field
  ChangeDirection heart_rate_change_direction;
  HealthValue steps_today;

  bool operator==(const HealthMetrics &other) const {
    return heart_rate == other.heart_rate &&
           heart_rate_change_direction == other.heart_rate_change_direction &&
           steps_today == other.steps_today;
  }
  bool operator!=(const HealthMetrics &other) const {
    return !operator==(other);
  }
};

class EventMonitor {
 public:
  EventMonitor();
  ~EventMonitor();

  class BatterySubscriber {
   public:
    virtual void BatteryStateChanged(BatteryState) = 0;
  };
  class BTConnSubscriber {
   public:
    virtual void BTConnStateChanged(bool) = 0;
  };

  void Subscribe(BatterySubscriber *);
  void Unsubscribe(BatterySubscriber *);
  void Subscribe(BTConnSubscriber *);
  void Unsubscribe(BTConnSubscriber *);

  class HealthSubscriber {
   public:
    virtual void HealthMetricsChanged(const HealthMetrics &) = 0;
  };

  void Subscribe(HealthSubscriber *);
  void Unsubscribe(HealthSubscriber *);

#if defined(PBL_HEALTH)
  const HealthMetrics &GetHealthMetrics() const { return health_metrics_; }
#endif

  BatteryState GetBatteryState() const { return battery_state_; }

 private:
  static void BatteryCallback(BatteryChargeState);
  static void BTCallback(bool);
  static void HealthCallback(HealthEventType, void *);

  void NotifyBattery(BatteryChargeState);
  void NotifyBT(bool);
  void NotifyHealth(HealthEventType);

 private:
  BatteryState battery_state_;
  Vector<BatterySubscriber *> battery_subscribers_;
  Vector<BTConnSubscriber *> bt_subscribers_;

#if defined(PBL_HEALTH)
  HealthMetrics health_metrics_;
  Vector<HealthSubscriber *> health_subscribers_;
#endif
};
