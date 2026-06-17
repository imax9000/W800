#pragma once

#include <bitset>

#include "buffer.h"
#include "eventmonitor.h"
#include "settings.h"
#include "vector.h"
#include "weather.h"

enum class Trigger {
  Settings,
  Weather,
  Battery,
  Health,
  Date,

  MAX,  // used as the total number of different values.
};

typedef std::bitset<int(Trigger::MAX)> TriggerMask;

class DataProvider : public Settings::Subscriber,
                     public Weather::Subscriber,
                     public EventMonitor::BatterySubscriber,
                     public EventMonitor::HealthSubscriber,
                     public EventMonitor::TimeSubscriber {
 public:
  DataProvider(Settings& conf, Weather& weather, EventMonitor& em);
  ~DataProvider();

  void GetData(DataSource s, BufferView& out, InfoSlot slot);

  virtual void SettingsChanged();
  virtual void WeatherUpdated();
  virtual void BatteryStateChanged(BatteryState);
  virtual void HealthMetricsChanged(const HealthMetrics&);
  virtual void TimeTick(struct tm*, TimeUnits);

  class Subscriber {
   public:
    virtual void DataChanged() = 0;
  };

  void Subscribe(Subscriber*, DataSource);
  void Unsubscribe(Subscriber*);

 private:
  struct Subscription {
    Subscriber* subscriber;
    DataSource dataSource;

    bool operator==(const Subscription& other) const {
      return subscriber == other.subscriber && dataSource == other.dataSource;
    }
    bool operator!=(const Subscription& other) const {
      return !operator==(other);
    }
  };

  void NotifySubscribers(TriggerMask);
  inline void NotifySubscribers(Trigger t) {
    NotifySubscribers(TriggerMask(1 << int(t)));
  }

  Vector<Subscription> subscribers_;
  Settings& settings_;
  Weather& weather_;
  EventMonitor& em_;
};
