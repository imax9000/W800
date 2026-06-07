#pragma once

extern "C" {
#include <pebble.h>
}

#include "settings.h"
#include "tapmonitor.h"

class MainWindow : public TapMonitor::Subscriber {
 public:
  MainWindow(Settings &settings);
  virtual ~MainWindow();
  MainWindow(MainWindow const &) = delete;
  void operator=(MainWindow const &) = delete;

  void Show();
  Window *window() { return window_; }

  virtual void TapStateChanged(bool);

  void update_fourSlot(bool tap);

 private:
  void OnLoad();
  void OnUnload();
  static void HandleLoad(Window *);
  static void HandleUnload(Window *);

 private:
  Window *window_;
  Settings &settings_;
};

extern MainWindow *globalWindow;
extern bool tapTrigger;

void background_update_proc(Layer *layer, GContext *ctx);
void toggle_update_proc(Layer *layer, GContext *ctx);
void update_time(struct tm *tick_time, TimeUnits units_changed, bool firstRun);

// Fonts
extern GFont s_font_hour;
extern GFont s_font_second;
extern GFont s_font_hour_big;
extern GFont s_font_4char;
extern GFont s_font_infobig;
extern GFont s_font_infosmall;
extern GFont s_font_bat;

// Text Layers
extern TextLayer *s_layer_hour;
extern TextLayer *s_layer_second;
extern TextLayer *s_layer_4char;
extern TextLayer *s_layer_infobar_right;
extern TextLayer *s_layer_infobar_left;
extern TextLayer *s_layer_bottombar;

extern TextLayer *s_layer_weatherTop;
extern TextLayer *s_layer_weatherBottom;
extern TextLayer *s_layer_branding_top;
extern TextLayer *s_layer_branding_bottom;

// Canvas Bitmap Layer
extern Layer *s_layer_background;
extern Layer *s_layer_toggle;

// Bitmap Layers
extern BitmapLayer *s_layer_pm;

// Bitmaps
extern GBitmap *s_bitmap_sheet_branding;
extern GBitmap *s_bitmap_sheet_toggles;

extern GBitmap *s_bitmap_background;
extern GBitmap *s_bitmap_brand_logo;
extern GBitmap *s_bitmap_brand_top;
extern GBitmap *s_bitmap_brand_bottom;
extern GBitmap *s_bitmap_brand_labels;
extern GBitmap *s_bitmap_brand_bg;
extern GBitmap *s_bitmap_toggle_label;
extern GBitmap *s_bitmap_toggle_enabled;
extern GBitmap *s_bitmap_toggle_battery;
extern GBitmap *s_bitmap_toggle_charge;
extern GBitmap *s_bitmap_toggle_pm;

// Palettes
extern GColor *cornerPalette;
extern GColor *brandingPalette;
extern GColor *brandingPalette2;
extern GColor *togglePalette;
