#pragma once

extern "C" {
#include <pebble.h>
}

#include "settings.h"

class MainWindow {
 public:
  MainWindow(ClaySettings& settings);
  virtual ~MainWindow();
  void Show();
  Window* window() { return window_; }

 private:
  void OnLoad();
  void OnUnload();
  static void HandleLoad(Window*);
  static void HandleUnload(Window*);

 private:
  Window* window_;
  ClaySettings& settings_;
};
