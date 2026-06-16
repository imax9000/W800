#pragma once

#include "pebble.h"
#include "vector.h"

class TapMonitor {
 public:
  TapMonitor();
  ~TapMonitor();

  TapMonitor(TapMonitor const&) = delete;
  void operator=(TapMonitor const&) = delete;

  class Subscriber {
   public:
    virtual void TapStateChanged(bool) = 0;
  };

  void Subscribe(Subscriber*);
  void Unsubscribe(Subscriber*);

 private:
  static void TapCallback(AccelAxisType axis, int32_t direction);
  void HandleTap(AccelAxisType axis, int32_t direction);
  static void HandleTimeout(void*);

  void NotifySubscribers(bool state);

  // Note: set to non-NULL only while a timer is running.
  AppTimer* timer_ = NULL;

  Vector<Subscriber*> subscribers_;
};
