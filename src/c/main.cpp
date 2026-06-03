// W800 by JohnEdwa
// Version 0.10
//
// I'm a hobby coder at best, and this is my very first Pebble Watchface,
// 	so most of the code I've used here is just the first thing that worked,
// 	maybe slightly cleaned up.
//
// I would highly advice not to use any of this as a base for your own project.

#include <new>

extern "C" {
#include <pebble.h>
}

#include "appmessage.h"
#include "debug.h"
#include "global.h"
#include "mainwindow.h"
#include "settings.h"
#include "weather.h"

void init() {
#if DEBUG
  APP_LOG(APP_LOG_LEVEL_DEBUG, "Init - heap used %d, heap free %d",
          (int)heap_bytes_used(), (int)heap_bytes_free());
#endif

  conf.load();
  load_weather();
}

int main(void) {
  init();

  DEBUG_LOG("Main Window Creation - heap used %d, heap free %d",
            (int)heap_bytes_used(), (int)heap_bytes_free());
  MainWindow window(conf);

  DEBUG_LOG("Opening App Message - heap used %d, heap free %d",
            (int)heap_bytes_used(), (int)heap_bytes_free());
  AppMessage msg(window, conf, weather);

  window.Show();

  DEBUG_LOG("Init Done - heap used %d, heap free %d", (int)heap_bytes_used(),
            (int)heap_bytes_free());

  app_event_loop();
}

void* operator new(std::size_t count) { return malloc(count); }
void operator delete(void* ptr) { free(ptr); }
void operator delete(void* ptr, size_t) { free(ptr); }
