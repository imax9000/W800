#pragma once

#include "pebble.h"
#include "settings.h"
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

class EventMonitor : public Settings::Subscriber {
 public:
  EventMonitor(Settings &);
  ~EventMonitor();

  virtual void SettingsChanged();

  class BatterySubscriber {
   public:
    virtual void BatteryStateChanged(BatteryState) = 0;
  };
  class BTConnSubscriber {
   public:
    virtual void BTConnStateChanged(bool) = 0;
  };
  class TimeSubscriber {
   public:
    virtual void TimeTick(struct tm *, TimeUnits) = 0;
  };

  void Subscribe(BatterySubscriber *);
  void Unsubscribe(BatterySubscriber *);
  void Subscribe(BTConnSubscriber *);
  void Unsubscribe(BTConnSubscriber *);
  void Subscribe(TimeSubscriber *, TimeUnits);
  void Unsubscribe(TimeSubscriber *);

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
  struct tm *GetTime() const;

 private:
  static void BatteryCallback(BatteryChargeState);
  static void BTCallback(bool);
  static void HealthCallback(HealthEventType, void *);
  static void TickCallback(struct tm *, TimeUnits);

  void NotifyBattery(BatteryChargeState);
  void NotifyBT(bool);
  void NotifyHealth(HealthEventType);
  void NotifyTime(struct tm *, TimeUnits);

  void HealthInit();
  void HealthDeinit();

  struct TimeSubscription {
    TimeSubscriber *subscriber;
    TimeUnits units;

    bool operator==(const TimeSubscription &other) const {
      return subscriber == other.subscriber && units == other.units;
    }
    bool operator!=(const TimeSubscription &other) const {
      return !operator==(other);
    }
  };
  TimeUnits SmallestRequiredTimeUnit();
  void UpdateTickSubscription();

 private:
  Settings &settings_;
  BatteryState battery_state_;
  Vector<BatterySubscriber *> battery_subscribers_;
  Vector<BTConnSubscriber *> bt_subscribers_;
  Vector<TimeSubscription> time_subscribers_;
  TimeUnits current_tick_rate_;
  bool health_enabled_;

#if defined(PBL_HEALTH)
  HealthMetrics health_metrics_;
  Vector<HealthSubscriber *> health_subscribers_;
#endif
};
