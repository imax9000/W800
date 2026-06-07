#pragma once

extern "C" {
#include <pebble.h>
}

#include "buffered_text_layer.h"
#include "dataprovider.h"
#include "dataslot.h"
#include "settings.h"
#include "tapmonitor.h"

class MainWindow : public TapMonitor::Subscriber {
 public:
  MainWindow(Settings &settings, DataProvider &provider);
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
  DataSlot top_branding_;
  DataSlot bottom_branding_;
  DataSlot four_char_slot_;
  DataSlot top_left_slot_;
  DataSlot top_right_slot_;
  DataSlot bottom_left_slot_;
  DataSlot bottom_right_slot_;
  DataSlot bottom_joined_slot_;

  BufferedTextLayer s_layer_4char;
  BufferedTextLayer s_layer_infobar_right;
  BufferedTextLayer s_layer_infobar_left;
  BufferedTextLayer s_layer_bottombar;
  BufferedTextLayer s_layer_bottombar_left;
  BufferedTextLayer s_layer_bottombar_right;
  BufferedTextLayer s_layer_weatherTop;
  BufferedTextLayer s_layer_weatherBottom;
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
