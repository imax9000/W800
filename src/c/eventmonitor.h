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

  BatteryState GetBatteryState() const { return battery_state_; }

 private:
  static void BatteryCallback(BatteryChargeState);
  static void BTCallback(bool);

  void NotifyBattery(BatteryChargeState);
  void NotifyBT(bool);

 private:
  BatteryState battery_state_;
  Vector<BatterySubscriber *> battery_subscribers_;
  Vector<BTConnSubscriber *> bt_subscribers_;
};
