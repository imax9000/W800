#pragma once

#include "buffered_text_layer.h"
#include "dataprovider.h"
#include "dataslot.h"
#include "eventmonitor.h"
#include "pebble.h"
#include "settings.h"
#include "tapmonitor.h"

class Weather;

class MainWindow : public TapMonitor::Subscriber,
                   public EventMonitor::BatterySubscriber,
                   public EventMonitor::BTConnSubscriber {
 public:
  MainWindow(Settings &settings, DataProvider &provider, TapMonitor &tm,
             EventMonitor &em);
  virtual ~MainWindow();
  MainWindow(MainWindow const &) = delete;
  void operator=(MainWindow const &) = delete;

  void Show();
  Window *window() { return window_; }

  virtual void TapStateChanged(bool);
  virtual void BatteryStateChanged(BatteryState);
  virtual void BTConnStateChanged(bool);

  static void toggle_update_proc(Layer *layer, GContext *ctx);
  static void background_update_proc(Layer *layer, GContext *ctx);
  void update_time(struct tm *tick_time, TimeUnits units_changed,
                   bool firstRun);
  static void TickHandler(struct tm *, TimeUnits);

 private:
  void OnLoad();
  void OnUnload();
  static void HandleLoad(Window *);
  static void HandleUnload(Window *);

 private:
  Window *window_;
  Settings &settings_;
  TapMonitor &tm_;
  EventMonitor &em_;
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

  Font s_font_hour;
  Font s_font_second;
  Font s_font_hour_big;
  Font s_font_4char;
  Font s_font_infobig;
  Font s_font_infosmall;
  Font s_font_bat;

  bool bt_connected_;
};

extern MainWindow *globalWindow;
extern bool tapTrigger;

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
