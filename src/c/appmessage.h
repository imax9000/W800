#pragma once

extern "C" {
#include <pebble.h>
}

#include "mainwindow.h"
#include "settings.h"
#include "weather.h"

class AppMessage {
 public:
  AppMessage(MainWindow &window, ClaySettings &conf, WeatherData &weather);
  ~AppMessage();

 private:
  MainWindow &window_;
  ClaySettings &settings_;
  WeatherData &weather_;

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
