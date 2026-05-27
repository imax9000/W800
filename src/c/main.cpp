// W800 by JohnEdwa
// Version 0.10
//
// I'm a hobby coder at best, and this is my very first Pebble Watchface,
// 	so most of the code I've used here is just the first thing that worked,
// 	maybe slightly cleaned up.
//
// I would highly advice not to use any of this as a base for your own project.

extern "C" {
#include <pebble.h>
}

#include "debug.h"
#include "global.h"
#include "mainwindow.h"
#include "settings.h"

void init() {
#if DEBUG
  APP_LOG(APP_LOG_LEVEL_DEBUG, "Init - heap used %d, heap free %d",
          (int)heap_bytes_used(), (int)heap_bytes_free());
#endif

  conf.load();
  load_weather();

#if DEBUG
  APP_LOG(APP_LOG_LEVEL_DEBUG,
          "Opening App Message - heap used %d, heap free %d",
          (int)heap_bytes_used(), (int)heap_bytes_free());
#endif
  // Open AppMessage connection
  app_message_register_inbox_received(inbox_received_handler);
  app_message_register_inbox_dropped(inbox_dropped_callback);
  app_message_register_outbox_failed(outbox_failed_callback);
  app_message_register_outbox_sent(outbox_sent_callback);
  app_message_open(768, 64);
}

int main(void) {
  init();

#if DEBUG
  APP_LOG(APP_LOG_LEVEL_DEBUG,
          "Main Window Creation - heap used %d, heap free %d",
          (int)heap_bytes_used(), (int)heap_bytes_free());
#endif

  MainWindow window(conf);
  s_main_window = window.window();
  window.Show();

#if DEBUG
  APP_LOG(APP_LOG_LEVEL_DEBUG, "Init Done - heap used %d, heap free %d",
          (int)heap_bytes_used(), (int)heap_bytes_free());
#endif

  app_event_loop();
}

void operator delete(void* ptr) { free(ptr); }
void operator delete(void* ptr, size_t) { free(ptr); }
