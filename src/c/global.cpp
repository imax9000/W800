#include "global.h"

#include "debug.h"
#include "mainwindow.h"
#include "settings.h"
#include "vibes.h"
#include "weather.h"

bool s_jsReady = 0;

HealthValue bpmOld = 0;
HealthValue bpmValue = 0;
HealthValue stepsValue = 0;
char hrArrow = ' ';

bool bluetoothState = false;
bool bluetoothStateOld = true;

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

// -----------------
// HANDLER FUNCTIONS
//------------------

// Keeps track of battery state
void handle_battery(BatteryChargeState charge_state) {
  DEBUG_LOG("handle_battery: plugged: %d, charge: %d, state: %d",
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
  DEBUG_LOG("handle_bluetooth: %d", connected);
  bluetoothState = connected;
  if (!connected && conf.btDCVibe != 0 && bluetoothStateOld == true) {
    Vibes::GetInstance().Do(Vibes::Pattern(conf.btDCVibe));
  } else if (connected && conf.btConVibe != 0 && bluetoothStateOld == false) {
    Vibes::GetInstance().Do(Vibes::Pattern(conf.btConVibe));
  }
  if (bluetoothStateOld != bluetoothState) {
    bluetoothStateOld = bluetoothState;
    layer_mark_dirty(s_layer_toggle);
  }
}

// Handle Health Events
#if defined(PBL_HEALTH)
void handle_health(HealthEventType event, void *context) {
  DEBUG_LOG("update_health : %d", event);

  if (event == HealthEventSignificantUpdate ||
      event == HealthEventHeartRateUpdate) {
    bpmValue = health_service_peek_current_value(HealthMetricHeartRateBPM);
    hrArrow = bpmValue > bpmOld ? ')' : (bpmValue < bpmOld ? '(' : ' ');
    if (bpmOld != bpmValue) {
      bpmOld = bpmValue;
      if (globalWindow != NULL) {
        globalWindow->update_fourSlot(false);
      }
    }
  }
  if (event == HealthEventSignificantUpdate ||
      event == HealthEventMovementUpdate) {
    stepsValue = health_service_sum_today(HealthMetricStepCount);
    if (globalWindow != NULL) {
      globalWindow->update_fourSlot(false);
    }
  }
}
#endif

// Gets the correct buffer data for the info slots
char *getSlotData(char *inBuf, bool tap) {
  // DEBUG_LOG("getSlotData");
  static char outBuf[16] = {};
  strcpy(outBuf, inBuf);

  if ((tap && tapTrigger) || (!tap && !tapTrigger)) {
    RegularDataSource confValue = RegularDataSource::Blank;
    unsigned char styleValue = 255;
    bool left = NULL;
    static char buf[16] = {};
    strcpy(buf, "");

    if (inBuf == s_bufferInfoLeft) {
      confValue = tap ? (conf.infoLeftDataTap != RegularDataSource::Disabled
                             ? conf.infoLeftDataTap
                             : conf.infoLeftData)
                      : conf.infoLeftData;
      styleValue = conf.infoLeftStyle;
      left = true;
    } else if (inBuf == s_bufferInfoRight) {
      confValue = tap ? (conf.infoRightDataTap != RegularDataSource::Disabled
                             ? conf.infoRightDataTap
                             : conf.infoRightData)
                      : conf.infoRightData;
      styleValue = conf.infoRightStyle;
      left = false;
    } else if (inBuf == s_bufferBottomLeft) {
      confValue = tap ? (conf.bottomLeftDataTap != RegularDataSource::Disabled
                             ? conf.bottomLeftDataTap
                             : conf.bottomLeftData)
                      : conf.bottomLeftData;
      styleValue = conf.bottomStyle;
      left = true;
    } else if (inBuf == s_bufferBottomRight) {
      confValue = tap ? (conf.bottomRightDataTap != RegularDataSource::Disabled
                             ? conf.bottomRightDataTap
                             : conf.bottomRightData)
                      : conf.bottomRightData;
      styleValue = conf.bottomStyle;
      left = false;
    } else if (inBuf == s_bufferFourData) {
      confValue = tap ? (conf.fourDataTap != RegularDataSource::Disabled
                             ? conf.fourDataTap
                             : conf.fourData)
                      : conf.fourData;
      styleValue = 1;
      left = true;
    }

    time_t temp = time(NULL);
    struct tm *tick_time = localtime(&temp);

    switch (confValue) {
      // Disabled / Hidden
      case RegularDataSource::Disabled:
        strcpy(buf, " ");
        break;
      // Day Word
      case RegularDataSource::DayOfWeek:
        strftime(buf, sizeof(buf), "%a", tick_time);
        break;
      // Month Word
      case RegularDataSource::MonthName:
        strftime(buf, sizeof(buf), "%b", tick_time);
        break;
      // Date Numbers
      case RegularDataSource::Date:
        if (inBuf != s_bufferFourData)
          snprintf(buf, sizeof(buf), "%-5s", getDateString(false, 0));
        else
          snprintf(buf, sizeof(buf), "%-4s", getDateString(true, 0));
        break;
      // Year Numbers
      case RegularDataSource::Year:
        strftime(buf, sizeof(buf), "%Y", tick_time);
        break;
      // Day Number
      case RegularDataSource::DayOfMonth:
        snprintf(buf, sizeof(buf), "%2s", getDateString(false, 2));
        break;
      // Week Number
      case RegularDataSource::WeekNumber:
        strftime(buf, sizeof(buf), "%U", tick_time);
        break;
      // Month Number
      case RegularDataSource::MonthNumber:
        snprintf(buf, sizeof(buf), "%2s", getDateString(false, 1));
        break;
      // Battery Level
      case RegularDataSource::BatteryLevel:
      case RegularDataSource::BatteryLevelNoPercentSign:
        if (batteryCharge == 1)
          snprintf(buf, sizeof(buf), "Chrg");
        else if (batteryCharge == 2)
          snprintf(buf, sizeof(buf), "Plug");
        else
          snprintf(
              buf, sizeof(buf),
              confValue == RegularDataSource::BatteryLevel ? "%3d%%" : "%3d",
              (int)batteryLevel * 10);
        break;
      // Steps
      case RegularDataSource::Steps:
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
      case RegularDataSource::Heartrate:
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
      case RegularDataSource::WeatherCurrentTemperature:
        snprintf(buf, sizeof(buf), "%3s%c", weather.tempCur,
                 (conf.weatherTempUnit == 1
                      ? (inBuf == s_bufferFourData ? '#' : 'C')
                      : (conf.weatherTempUnit == 2
                             ? (inBuf == s_bufferFourData ? '@' : 'F')
                             : 'K')));
        break;
      // Sunrise / Sunset
      case RegularDataSource::SunriseTime:
      case RegularDataSource::SunsetTime:
        snprintf(buf, sizeof(buf), left ? "%5.5s " : " %5.5s",
                 confValue == RegularDataSource::SunriseTime ? weather.sunrise
                                                             : weather.sunset);
        break;

      // Conditions String
      case RegularDataSource::CurrentConditions:
      case RegularDataSource::ForecastConditions:;
        {
          int wLength = (confValue == RegularDataSource::CurrentConditions
                             ? strlen(weather.condDesc)
                             : strlen(weather.condForecast));
          if (wLength <= (styleValue == 1 ? 16 : 12)) {
            if (left)
              snprintf(outBuf, sizeof(buf), "%.*s", (int)(wLength / 2),
                       (confValue == RegularDataSource::CurrentConditions
                            ? weather.condDesc
                            : weather.condForecast));
            else
              snprintf(outBuf, sizeof(buf), "%s",
                       (confValue == RegularDataSource::CurrentConditions
                            ? weather.condDesc
                            : weather.condForecast) +
                           wLength - (wLength - (wLength / 2)));
          }
          if (wLength > (styleValue == 1 ? 16 : 12)) {
            if (left)
              snprintf(outBuf, sizeof(buf), "%.*s", styleValue == 1 ? 8 : 6,
                       (confValue == RegularDataSource::CurrentConditions
                            ? weather.condDesc
                            : weather.condForecast));
            else
              snprintf(outBuf, sizeof(buf), "%.*s", styleValue == 1 ? 8 : 6,
                       ((confValue == RegularDataSource::CurrentConditions
                             ? weather.condDesc
                             : weather.condForecast) +
                        (styleValue == 1 ? 8 : 6)));
          }
          break;
        }
      default:
        strcpy(buf, " ");
        break;
    }

    // Finally center the buffers properly.
    if (confValue != RegularDataSource::CurrentConditions &&
        confValue != RegularDataSource::ForecastConditions) {
      if (inBuf == s_bufferFourData) {
        snprintf(outBuf, sizeof(outBuf), "%4s", buf);
      } else {
        auto width = (size_t)((styleValue == 1) ? 8 : 6);
        auto len = strnlen(buf, sizeof(buf));

        if (len >= width) {
          strncpy(outBuf, buf, width);
          outBuf[width] = '\0';
        } else {
          auto empty = width - len;
          auto addSpacesInner = empty / 2;
          auto addSpacesOuter =
              empty / 2 + empty % 2;  // bias away from screen edges

          auto l = addSpacesInner, r = addSpacesOuter;
          if (left) {
            l = addSpacesOuter;
            r = addSpacesInner;
          }
          memset(outBuf, ' ', l);
          memcpy(outBuf + l, buf, len);
          memset(outBuf + l + len, ' ', r);
          outBuf[width] = '\0';
        }

        // auto halfWidth = (styleValue == 1) ? 4 : 3;
        // auto halfLen = strnlen(buf, sizeof(buf)) / 2;
        // if (left) halfLen = (strnlen(buf, sizeof(buf)) + 1) / 2;
        // snprintf(outBuf, sizeof(outBuf), "%*s%*s", (int)(halfWidth +
        // halfLen),
        //          buf, (int)(halfWidth - halfLen), "");
      }
    }
  }
  return outBuf;
}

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
    globalWindow->update_fourSlot(false);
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
