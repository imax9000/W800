#pragma once

extern "C" {
#include <pebble.h>
}

// Persistent storage key
#define VERSION 81
#define SETTINGS_KEY 1
#define WEATHER_KEY 2

// Draws are referenced to these if the layout changes.
#if defined(PBL_RECT)
#define SCREENTOP 29
#define SCREENLEFT 4
#else
#define SCREENTOP 35
#define SCREENLEFT 22
#endif

extern bool s_jsReady;

extern HealthValue bpmOld;
extern HealthValue bpmValue;
extern HealthValue stepsValue;
extern char hrArrow;

extern AppTimer *s_vibe_timer;
extern unsigned char tapDuration;
extern bool tapTrigger;
extern bool vibeTrigger;

extern bool bluetoothState;
extern bool bluetoothStateOld;
extern bool quietTimeState;

extern unsigned char batteryLevel;
extern unsigned char batteryCharge;

// Windows
extern Window *s_main_window;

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

// Static Buffers (One larger than max size to account for end char)
extern char s_bufferHour[6];
extern char s_bufferSecond[3];
extern char s_bufferFourData[5];
extern char s_bufferInfoLeft[9];
extern char s_bufferInfoRight[9];
extern char s_bufferBottomLeft[9];
extern char s_bufferBottomRight[9];
extern char s_bufferBottom[17];
extern char s_bufferWeatherTop[64];
extern char s_bufferWeatherBottom[64];

// Define our Weather data struct
typedef struct WeatherData {
  unsigned char provider;
  unsigned long timeStamp;
  char tempCur[5];
  char tempMin[5];
  char tempMax[5];

  char sunset[6];
  char sunrise[6];

  char location[64];
  char condMain[32];
  char condDesc[32];
  char condForecast[32];

  int retryTimer;
  int retryCount;
} WeatherData;
extern WeatherData weather;

void handle_battery(BatteryChargeState charge_state);
void handle_bluetooth(bool connected);
void handle_tap(AccelAxisType axis, int32_t direction);
void handle_health(HealthEventType event, void *context);
void tick_handler(struct tm *tick_time, TimeUnits units_changed);
void update_time(struct tm *tick_time, TimeUnits units_changed, bool firstRun);
void timeInit();

char *getSlotData(char *inBuf, bool tap);
void setWeatherData(TextLayer *layer, char *inBuf, unsigned char bufSize,
                    bool tap);

void update_fourSlot(bool tap);
void background_update_proc(Layer *layer, GContext *ctx);
void toggle_update_proc(Layer *layer, GContext *ctx);
void main_window_load(Window *window);
void main_window_unload(Window *window);

void save_weather();
void load_weather();
void clear_weather();
void get_weather();

void save_settings();
void default_settings();
void load_settings();
void inbox_received_handler(DictionaryIterator *iter, void *context);
void inbox_dropped_callback(AppMessageResult reason, void *context);
void outbox_failed_callback(DictionaryIterator *iterator,
                            AppMessageResult reason, void *context);
void outbox_sent_callback(DictionaryIterator *iterator, void *context);

void init();
void vibes_pwm(int8_t strength, uint16_t duration, bool twice);
char *upcase(char *str);
void editTextLayer(TextLayer *layer, GRect location, GColor colour,
                   GColor background, GFont font, GTextAlignment alignment);
char *getDateString(bool four, unsigned char mode);
