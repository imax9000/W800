#pragma once

#include "pebble.h"
#include "vector.h"

class MainWindow;
class Settings;
class Weather;

class AppMessage {
 public:
  AppMessage(MainWindow &window, Settings &conf, Weather &weather);
  ~AppMessage();

  class ReadySubscriber {
   public:
    virtual void PhoneReady() = 0;
  };
  void Subscribe(ReadySubscriber *);
  void Unsubscribe(ReadySubscriber *);

 private:
  MainWindow &window_;
  Settings &settings_;
  Weather &weather_;
  Vector<ReadySubscriber *> ready_subscribers_;
  bool phone_ready_ = false;

 private:
  static void HandleInboxReceived(DictionaryIterator *iterator, void *context);
  static void HandleInboxDropped(AppMessageResult reason, void *context);
  static void HandleOutboxSent(DictionaryIterator *iterator, void *context);
  static void HandleOutboxFailed(DictionaryIterator *iterator,
                                 AppMessageResult reason, void *context);

  void OnInboxReceived(DictionaryIterator *iterator);
  void OnInboxDropped(AppMessageResult reason);
  void OnOutboxSent(DictionaryIterator *iterator);
  void OnOutboxFailed(DictionaryIterator *iterator, AppMessageResult reason);
};
