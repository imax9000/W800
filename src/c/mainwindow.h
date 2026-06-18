#pragma once

#include "buffered_text_layer.h"
#include "dataprovider.h"
#include "dataslot.h"
#include "eventmonitor.h"
#include "pebble.h"
#include "settings.h"
#include "tapmonitor.h"

class Vibes;
class Weather;

class MainWindow : public TapMonitor::Subscriber,
                   public EventMonitor::BatterySubscriber,
                   public EventMonitor::BTConnSubscriber,
                   public EventMonitor::TimeSubscriber {
 public:
  MainWindow(Settings &settings, DataProvider &provider, TapMonitor &tm,
             EventMonitor &em, Vibes &vibes);
  virtual ~MainWindow();
  MainWindow(MainWindow const &) = delete;
  void operator=(MainWindow const &) = delete;

  void Show();
  Window *window() { return window_; }

  virtual void TapStateChanged(bool);
  virtual void BatteryStateChanged(BatteryState);
  virtual void BTConnStateChanged(bool);
  virtual void TimeTick(struct tm *, TimeUnits);

  static void layer_update_proc(Layer *layer, GContext *ctx);
  void DrawTogglesLayer(Layer *layer, GContext *ctx);
  void DrawBackgroundLayer(Layer *layer, GContext *ctx);
  void DrawScreenLayer(Layer *layer, GContext *ctx);
  void ConfigureScreenLayer();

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
  Vibes &vibes_;
  DataSlot top_weatherbox_;
  DataSlot bottom_weatherbox_;
  DataSlot four_char_slot_;
  DataSlot top_left_slot_;
  DataSlot top_right_slot_;
  DataSlot bottom_left_slot_;
  DataSlot bottom_right_slot_;
  DataSlot bottom_joined_slot_;

  BufferedTextLayer s_layer_hour;
  BufferedTextLayer s_layer_second;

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

  Bitmap s_bitmap_background;
  Bitmap s_bitmap_sheet_branding;
  Bitmap s_bitmap_sheet_toggles;
  Bitmap s_bitmap_brand_labels;

  SubBitmap s_bitmap_brand_bg;
  SubBitmap s_bitmap_brand_logo;
  SubBitmap s_bitmap_brand_top;
  SubBitmap s_bitmap_brand_bottom;
  SubBitmap s_bitmap_toggle_enabled;
  SubBitmap s_bitmap_toggle_battery;
  SubBitmap s_bitmap_toggle_charge;
  SubBitmap s_bitmap_toggle_label;
  SubBitmap s_bitmap_toggle_pm;

  SubBitmap label_light;
  SubBitmap label_next;
  SubBitmap label_prev;

  BitmapLayerWrapper s_layer_pm;

  LayerWithData s_layer_background;
  LayerWithData layer_screen_;
  LayerWithData s_layer_toggle;

  bool bt_connected_;
};
