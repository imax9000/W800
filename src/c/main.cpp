// W800 by JohnEdwa
// Version 0.10
//
// I'm a hobby coder at best, and this is my very first Pebble Watchface,
// 	so most of the code I've used here is just the first thing that worked,
// 	maybe slightly cleaned up.
//
// I would highly advice not to use any of this as a base for your own project.

#include <memory>

#include "appmessage.h"
#include "debug.h"
#include "eventmonitor.h"
#include "global.h"
#include "mainwindow.h"
#include "pebble.h"
#include "settings.h"
#include "vibes.h"
#include "weather.h"

using namespace std;

void init() {
  DEBUG_LOG("Init - heap used %d, heap free %d", (int)heap_bytes_used(),
            (int)heap_bytes_free());
}

int main(void) {
  init();

  auto conf = make_unique<Settings>();
  conf->load();

  auto vibes = make_unique<Vibes>(*conf.get());
  auto tm = make_unique<TapMonitor>(*conf.get(), *vibes.get());
  auto em = make_unique<EventMonitor>(*conf.get());

  auto weather = make_unique<Weather>(*conf.get());

  auto provider =
      make_unique<DataProvider>(*conf.get(), *weather.get(), *em.get());
  DEBUG_LOG("Main Window Creation - heap used %d, heap free %d",
            (int)heap_bytes_used(), (int)heap_bytes_free());
  auto window = make_unique<MainWindow>(*conf.get(), *provider.get(), *tm.get(),
                                        *em.get(), *vibes.get());

  DEBUG_LOG("Opening App Message - heap used %d, heap free %d",
            (int)heap_bytes_used(), (int)heap_bytes_free());
  auto msg =
      make_unique<AppMessage>(*window.get(), *conf.get(), *weather.get());

  // This creates a reference loop, so we need to unsubscribe in this scope as
  // well, while both objects are alive.
  msg->Subscribe(weather.get());

  window->Show();

  DEBUG_LOG("Init Done - heap used %d, heap free %d", (int)heap_bytes_used(),
            (int)heap_bytes_free());

  app_event_loop();

  msg->Unsubscribe(weather.get());
}
