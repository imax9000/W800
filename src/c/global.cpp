#include "global.h"

#include "debug.h"
#include "mainwindow.h"
#include "settings.h"

// Static Buffers (One larger than max size to account for end char)
char s_bufferHour[6];
char s_bufferSecond[3];
char s_bufferFourData[5];
char s_bufferInfoLeft[9];
char s_bufferInfoRight[9];
char s_bufferBottomLeft[9];
char s_bufferBottomRight[9];
char s_bufferBottom[17];
char s_bufferWeatherTop[64];
char s_bufferWeatherBottom[64];

// Tick handles, just calls update_time.
void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  if (globalWindow != NULL) {
    globalWindow->update_time(tick_time, units_changed, false);
  }
}

// Mostly so we can call this after receiving configs
void timeInit() {
  DEBUG_LOG("timeInit");

  // Register with TickTimerService
  if (conf.mainTimeStyle == 3)
    tick_timer_service_subscribe(SECOND_UNIT, tick_handler);
  else
    tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);

  time_t temp = time(NULL);
  struct tm *tick_time = localtime(&temp);
  if (globalWindow != NULL) {
    globalWindow->update_time(tick_time, SECOND_UNIT, true);
  }
}

// Helper that makes a string ALL CAPS
char *upcase(char *str) {
  for (int i = 0; str[i] != 0; i++) {
    if (str[i] >= 'a' && str[i] <= 'z') {
      str[i] -= 0x20;
    }
  }
  return str;
}

// Helper function to edit text layers
void editTextLayer(TextLayer *layer, GRect location, GColor colour,
                   GColor background, GFont font, GTextAlignment alignment) {
  layer_set_frame(text_layer_get_layer(layer), location);
  text_layer_set_text_color(layer, colour);
  text_layer_set_background_color(layer, background);
  text_layer_set_font(layer, font);
  text_layer_set_text_alignment(layer, alignment);
  // return layer;
}

// Helper function to return a properly formatted date string.
char *getDateString(bool four, unsigned char mode) {
  time_t temp = time(NULL);
  struct tm *tick_time = localtime(&temp);
  static char dateStringBuffer[8] = {};

  const char *datestr[] = {
      "%2d%2d",  "%2d%02d",  "%02d%2d",  "%02d%02d",
      "%2d-%2d", "%2d-%02d", "%02d-%2d", "%02d-%02d",
  };

  if (mode == 0) {
    if (conf.dateStyle < 5)
      snprintf(dateStringBuffer, sizeof(dateStringBuffer),
               four ? datestr[conf.dateStyle - 1] : datestr[conf.dateStyle + 3],
               tick_time->tm_mon + 1, tick_time->tm_mday);
    else
      snprintf(dateStringBuffer, sizeof(dateStringBuffer),
               four ? datestr[conf.dateStyle - 5] : datestr[conf.dateStyle - 1],
               tick_time->tm_mday, tick_time->tm_mon + 1);
  } else if (mode == 1) {
    snprintf(dateStringBuffer, sizeof(dateStringBuffer),
             (conf.dateStyle == 1 || conf.dateStyle == 2 ||
              conf.dateStyle == 5 || conf.dateStyle == 7)
                 ? "%2d"
                 : "%02d",
             tick_time->tm_mon + 1);
  } else if (mode == 2) {
    snprintf(dateStringBuffer, sizeof(dateStringBuffer),
             (conf.dateStyle == 1 || conf.dateStyle == 3 ||
              conf.dateStyle == 5 || conf.dateStyle == 6)
                 ? "%2d"
                 : "%02d",
             tick_time->tm_mday);
  }
  return dateStringBuffer;
}
