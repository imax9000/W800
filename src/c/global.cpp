#include "global.h"

#include "debug.h"
#include "mainwindow.h"
#include "settings.h"
#include "weather.h"

bool s_jsReady = 0;

HealthValue bpmOld = 0;
HealthValue bpmValue = 0;
HealthValue stepsValue = 0;
char hrArrow = ' ';

AppTimer *s_vibe_timer;
unsigned char tapDuration = 0;
bool tapTrigger = 0;
bool vibeTrigger = 0;

bool bluetoothState = false;
bool bluetoothStateOld = true;
bool quietTimeState = false;

unsigned char batteryLevel = 0;
unsigned char batteryCharge = 0;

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

// clang-format off
static const uint32_t romanVibes[][7] = {
  {   0,  0,  0,  0,  0,  0,  0},
  { 120,  0,  0,  0,  0,  0,  0}, { 120,100,120,  0,  0,  0,  0}, { 120,100,120,100,120,  0,  0},
  { 120,100,320,  0,  0,  0,  0}, { 320,  0,  0,  0,  0,  0,  0}, { 320,100,120,  0,  0,  0,  0},
  { 320,100,120,100,120,  0,  0}, { 320,100,120,100,120,100,120}, { 120,100,320,120,320,  0,  0},
  { 320,120,320,  0,  0,  0,  0}, { 320,120,320,100,120,  0,  0}, { 320,120,320,100,120,100,120}
};
// clang-format on

// -----------------
// HANDLER FUNCTIONS
//------------------

// App timer that disables tap triggering when vibrating
void timout_timer_handler(void *context) { vibeTrigger = false; }

// Handles the vibrations
void vibrate(int8_t style) {
  vibeTrigger = true;
  s_vibe_timer = app_timer_register(1000, timout_timer_handler, NULL);

  quietTimeState = quiet_time_is_active();
  if (!quietTimeState) {
    switch (style) {
      case 1:
        vibes_pwm(conf.vibeStrength, 150, 0);
        break;
      case 2:
        vibes_pwm(conf.vibeStrength, 300, 0);
        break;
      case 3:
        vibes_pwm(conf.vibeStrength, 500, 0);
        break;
      case 4:
        vibes_pwm(conf.vibeStrength, 150, 1);
        break;
      case 5:
        vibes_pwm(conf.vibeStrength, 300, 1);
        break;
      case 6:
        vibes_pwm(conf.vibeStrength, 500, 1);
        break;
      case 7:;
        {
          time_t temp = time(NULL);
          struct tm *tick_time = localtime(&temp);
          char hour[4];
          strftime(hour, sizeof(hour), "%I", tick_time);
          VibePattern hourPat = {
              .durations = romanVibes[atoi(hour)],
              .num_segments = ARRAY_LENGTH(romanVibes[atoi(hour)]),
          };
          vibes_enqueue_custom_pattern(hourPat);
          break;
        }
      default:
        break;
    }
  }
}

// Keeps track of battery state
void handle_battery(BatteryChargeState charge_state) {
  if (DEBUG)
    APP_LOG(APP_LOG_LEVEL_DEBUG,
            "handle_battery: plugged: %d, charge: %d, state: %d",
            charge_state.is_plugged, charge_state.is_charging,
            charge_state.charge_percent);
  unsigned char oldCharge = batteryCharge;
  unsigned char oldLevel = batteryLevel;
  if (charge_state.is_charging)
    batteryCharge = 1;
  else if (charge_state.is_plugged)
    batteryCharge = 2;
  else
    batteryCharge = 0;
  batteryLevel = ((charge_state.charge_percent) / 10);

  if (oldLevel != batteryLevel || oldCharge != batteryCharge) {
    layer_mark_dirty(s_layer_toggle);
  }
}

// Keeps track of BT state
void handle_bluetooth(bool connected) {
  if (DEBUG) APP_LOG(APP_LOG_LEVEL_DEBUG, "handle_bluetooth: %d", connected);
  bluetoothState = connected;
  if (!connected && conf.btDCVibe != 0 && bluetoothStateOld == true) {
    vibrate(conf.btDCVibe);
  } else if (connected && conf.btConVibe != 0 && bluetoothStateOld == false) {
    vibrate(conf.btConVibe);
  }
  if (bluetoothStateOld != bluetoothState) {
    bluetoothStateOld = bluetoothState;
    layer_mark_dirty(s_layer_toggle);
  }
}

// Triggers on a tap
void handle_tap(AccelAxisType axis, int32_t direction) {
  if (DEBUG) APP_LOG(APP_LOG_LEVEL_DEBUG, "handle_tap");

  if (!tapTrigger && !vibeTrigger && conf.tapDuration > 0) {
    tick_timer_service_subscribe(SECOND_UNIT, tick_handler);
    tapTrigger = true;
    tapDuration = conf.tapDuration;
    // layer_mark_dirty(s_layer_background);
    update_fourSlot(true);
  }
}

// Handle Health Events
#if defined(PBL_HEALTH)
void handle_health(HealthEventType event, void *context) {
  if (DEBUG) APP_LOG(APP_LOG_LEVEL_DEBUG, "update_health : %d", event);

  if (event == HealthEventSignificantUpdate ||
      event == HealthEventHeartRateUpdate) {
    bpmValue = health_service_peek_current_value(HealthMetricHeartRateBPM);
    hrArrow = bpmValue > bpmOld ? ')' : (bpmValue < bpmOld ? '(' : ' ');
    if (bpmOld != bpmValue) {
      bpmOld = bpmValue;
      update_fourSlot(false);
    }
  }
  if (event == HealthEventSignificantUpdate ||
      event == HealthEventMovementUpdate) {
    stepsValue = health_service_sum_today(HealthMetricStepCount);
    update_fourSlot(false);
  }
}
#endif

// Gets the correct buffer data for the info slots
char *getSlotData(char *inBuf, bool tap) {
  // if (DEBUG) APP_LOG(APP_LOG_LEVEL_DEBUG, "getSlotData");
  static char outBuf[16] = {};
  strcpy(outBuf, inBuf);

  if ((tap && tapTrigger) || (!tap && !tapTrigger)) {
    unsigned char confValue = 255;
    unsigned char styleValue = 255;
    bool left = NULL;
    static char buf[16] = {};
    strcpy(buf, "");

    if (inBuf == s_bufferInfoLeft) {
      confValue = tap ? (conf.infoLeftDataTap > 0 ? conf.infoLeftDataTap
                                                  : conf.infoLeftData)
                      : conf.infoLeftData;
      styleValue = conf.infoLeftStyle;
      left = true;
    } else if (inBuf == s_bufferInfoRight) {
      confValue = tap ? (conf.infoRightDataTap > 0 ? conf.infoRightDataTap
                                                   : conf.infoRightData)
                      : conf.infoRightData;
      styleValue = conf.infoRightStyle;
      left = false;
    } else if (inBuf == s_bufferBottomLeft) {
      confValue = tap ? (conf.bottomLeftDataTap > 0 ? conf.bottomLeftDataTap
                                                    : conf.bottomLeftData)
                      : conf.bottomLeftData;
      styleValue = conf.bottomStyle;
      left = true;
    } else if (inBuf == s_bufferBottomRight) {
      confValue = tap ? (conf.bottomRightDataTap > 0 ? conf.bottomRightDataTap
                                                     : conf.bottomRightData)
                      : conf.bottomRightData;
      styleValue = conf.bottomStyle;
      left = false;
    } else if (inBuf == s_bufferFourData) {
      confValue =
          tap ? (conf.fourDataTap > 0 ? conf.fourDataTap : conf.fourData)
              : conf.fourData;
      styleValue = 1;
      left = true;
    }

    time_t temp = time(NULL);
    struct tm *tick_time = localtime(&temp);

    switch (confValue) {
      // Disabled / Hidden
      case 0:
        strcpy(buf, " ");
        break;
      // Day Word
      case 1:
        strftime(buf, sizeof(buf), "%a", tick_time);
        break;
      // Month Word
      case 2:
        strftime(buf, sizeof(buf), "%b", tick_time);
        break;
      // Date Numbers
      case 3:
        if (inBuf != s_bufferFourData)
          snprintf(buf, sizeof(buf), "%-5s", getDateString(false, 0));
        else
          snprintf(buf, sizeof(buf), "%-4s", getDateString(true, 0));
        break;
      // Year Numbers
      case 4:
        strftime(buf, sizeof(buf), "%Y", tick_time);
        break;
      // Day Number
      case 16:
        snprintf(buf, sizeof(buf), "%2s", getDateString(false, 2));
        break;
      // Week Number
      case 17:
        strftime(buf, sizeof(buf), "%U", tick_time);
        break;
      // Month Number
      case 18:
        snprintf(buf, sizeof(buf), "%2s", getDateString(false, 1));
        break;
      // Battery Level
      case 5:
      case 6:
        if (batteryCharge == 1)
          snprintf(buf, sizeof(buf), "Chrg");
        else if (batteryCharge == 2)
          snprintf(buf, sizeof(buf), "Plug");
        else
          snprintf(buf, sizeof(buf), confValue == 5 ? "%3d%%" : "%3d",
                   (int)batteryLevel * 10);
        break;
      // Steps
      case 7:
        if (inBuf == s_bufferFourData) {
          if (stepsValue < 10000) {
            snprintf(buf, sizeof(buf), "%4d", (int)stepsValue);
          } else {
            snprintf(buf, sizeof(buf), "%2d.%d", (int)(stepsValue / 1000),
                     (int)stepsValue / 100 % 10);
          }
        } else {
          snprintf(buf, sizeof(buf), left ? "%5d " : " %5d", (int)stepsValue);
        }
        break;
      // HeartRate
      case 8:
        if (inBuf == s_bufferFourData)
          snprintf(buf, sizeof(buf), "%3d", (int)bpmValue);
        else {
          if (left)
            snprintf(buf, sizeof(buf), "%c$%3d ", hrArrow, (int)bpmValue);
          else
            snprintf(buf, sizeof(buf), " $%3d%c", (int)bpmValue, hrArrow);
        }
        break;
      // Temperature current
      case 9:
        snprintf(buf, sizeof(buf), "%3s%c", weather.tempCur,
                 (conf.weatherTempUnit == 1
                      ? (inBuf == s_bufferFourData ? '#' : 'C')
                      : (conf.weatherTempUnit == 2
                             ? (inBuf == s_bufferFourData ? '@' : 'F')
                             : 'K')));
        break;
      case 10:
        break;
      case 11:
        break;
      // Sunrise / Sunset
      case 12:
      case 13:
        snprintf(buf, sizeof(buf), left ? "%5.5s " : " %5.5s",
                 confValue == 12 ? weather.sunrise : weather.sunset);
        break;

      // Conditions String
      case 14:
      case 15:;
        {
          int wLength = (confValue == 14 ? strlen(weather.condDesc)
                                         : strlen(weather.condForecast));
          if (wLength <= (styleValue == 1 ? 16 : 12)) {
            if (left)
              snprintf(
                  outBuf, sizeof(buf), "%.*s", (int)(wLength / 2),
                  (confValue == 14 ? weather.condDesc : weather.condForecast));
            else
              snprintf(
                  outBuf, sizeof(buf), "%s",
                  (confValue == 14 ? weather.condDesc : weather.condForecast) +
                      wLength - (wLength - (wLength / 2)));
          }
          if (wLength > (styleValue == 1 ? 16 : 12)) {
            if (left)
              snprintf(
                  outBuf, sizeof(buf), "%.*s", styleValue == 1 ? 8 : 6,
                  (confValue == 14 ? weather.condDesc : weather.condForecast));
            else
              snprintf(
                  outBuf, sizeof(buf), "%.*s", styleValue == 1 ? 8 : 6,
                  ((confValue == 14 ? weather.condDesc : weather.condForecast) +
                   (styleValue == 1 ? 8 : 6)));
          }
          break;
        }
      default:
        strcpy(buf, " ");
        break;
    }

    // Finally center the buffers properly.
    if (confValue != 14 && confValue != 15) {
      if (inBuf == s_bufferFourData) {
        snprintf(outBuf, sizeof(buf), "%4s", buf);
      } else {
        if (left)
          snprintf(
              outBuf, sizeof(buf), "%*s%*s",
              (int)((styleValue == 1 ? 4 : 3) + ((strlen(buf) + (2 / 2)) / 2)),
              buf,
              (int)((styleValue == 1 ? 4 : 3) - ((strlen(buf) + (2 / 2)) / 2)),
              "");
        else
          snprintf(outBuf, sizeof(buf), "%*s%*s",
                   (int)((styleValue == 1 ? 4 : 3) + (strlen(buf) / 2)), buf,
                   (int)((styleValue == 1 ? 4 : 3) - (strlen(buf) / 2)), "");
      }
    }
  }
  return outBuf;
}

// Tick handles, just calls update_time.
void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  update_time(tick_time, units_changed, false);
}

// Mostly so we can call this after receiving configs
void timeInit() {
  if (DEBUG) APP_LOG(APP_LOG_LEVEL_DEBUG, "timeInit");

  // Register with TickTimerService
  if (conf.mainTimeStyle == 3)
    tick_timer_service_subscribe(SECOND_UNIT, tick_handler);
  else
    tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);

  time_t temp = time(NULL);
  struct tm *tick_time = localtime(&temp);
  update_time(tick_time, SECOND_UNIT, true);
  update_fourSlot(false);
}

// Creates a custom Vibe pattern that emulates a strength setting
void vibes_pwm(int8_t strength, uint16_t duration, bool twice) {
  uint32_t pwm_segments[100];
  strength = strength + 3;
  uint8_t totalSegments = 0;
  if (strength >= 10) {
    if (twice) {
      pwm_segments[0] = duration / 2;
      pwm_segments[1] = duration / 3;
      pwm_segments[2] = duration / 2;
      totalSegments = 3;
    } else {
      pwm_segments[0] = duration;
      totalSegments = 1;
    }
  } else {
    totalSegments = (int)duration / 5;
    uint8_t currentSegment = 0;
    for (int i = 0; i < (int)duration / 10; i++) {
      pwm_segments[currentSegment] = strength;
      if ((twice == 1) && (i == totalSegments / 4))
        pwm_segments[currentSegment + 1] = (int)duration / 3;
      else
        pwm_segments[currentSegment + 1] = 10 - strength;
      currentSegment = currentSegment + 2;
    }
  }
  vibes_cancel();
  VibePattern pwm_pat = {.durations = pwm_segments,
                         .num_segments = totalSegments};
  vibes_enqueue_custom_pattern(pwm_pat);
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
