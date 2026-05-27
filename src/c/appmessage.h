#pragma once

extern "C" {
#include <pebble.h>
}

#include "mainwindow.h"

class AppMessage {
 public:
  AppMessage(MainWindow &window);
  ~AppMessage();

 private:
  MainWindow &window_;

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
