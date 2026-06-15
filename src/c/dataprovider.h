#pragma once

#include <bitset>

#include "buffer.h"
#include "settings.h"
#include "vector.h"
#include "weather.h"

enum class Trigger {
  Settings,
  Weather,
  Battery,
  Health,
  Time,

  MAX,  // used as the total number of different values.
};

typedef std::bitset<int(Trigger::MAX)> TriggerMask;

class DataProvider : public Settings::Subscriber, public Weather::Subscriber {
 public:
  DataProvider(Settings& conf, Weather& weather);
  ~DataProvider();

  void GetData(DataSource s, BufferView& out, InfoSlot slot);

  virtual void SettingsChanged();
  virtual void WeatherUpdated();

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

  Vector<Subscription> subscribers_;
  Settings& settings_;
  Weather& weather_;
};
