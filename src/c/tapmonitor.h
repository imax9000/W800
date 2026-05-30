#pragma once

extern "C" {
#include <pebble.h>
}

#include "vector.h"

class TapMonitor {
 public:
  typedef int SubscriberID;
  class Subscriber {
   public:
    virtual void TapStateChanged(bool) = 0;
  };

  void Subscribe(Subscriber*);
  void Unsubscribe(Subscriber*);

 private:
  static void HandleTap(AccelAxisType axis, int32_t direction);
  static void HandleTimeout(void*);

  void NotifySubscribers(bool state);

  // Note: set to non-NULL only while a timer is running.
  AppTimer* timer_ = NULL;

  Vector<Subscriber*> subscribers_;

  static TapMonitor instance_;

 public:
  static TapMonitor& GetInstance();
  TapMonitor(TapMonitor const&) = delete;
  void operator=(TapMonitor const&) = delete;

 private:
  TapMonitor();
};
