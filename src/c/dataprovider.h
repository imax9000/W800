#pragma once

#include "buffer.h"
#include "settings.h"
#include "vector.h"
#include "weather.h"

class DataProvider {
 public:
  DataProvider(Settings& conf, Weather& weather)
      : settings_(conf), weather_(weather) {}

  void GetData(DataSource s, BufferView& out, InfoSlot slot);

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

  Vector<Subscription> subscribers_;
  Settings& settings_;
  Weather& weather_;
};
