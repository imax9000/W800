#include "weather.h"

#include "debug.h"
#include "global.h"
#include "mainwindow.h"
#include "settings.h"

WeatherData weather;

// Clear weather persistent weather data.
void clear_weather() {
  weather.provider = 0;
  weather.timeStamp = 0;
  strcpy(weather.tempCur, "");
  strcpy(weather.tempMin, "");
  strcpy(weather.tempMax, "");
  strcpy(weather.sunset, "");
  strcpy(weather.sunrise, "");
  strcpy(weather.location, conf.enWeather ? "No data." : "Disabled.");
  strcpy(weather.condMain, "");
  strcpy(weather.condDesc, "");
  strcpy(weather.condForecast, "");

  weather.retryTimer = 0;
  weather.retryCount = 0;

  if (DEBUG) APP_LOG(APP_LOG_LEVEL_DEBUG, "Weather: Weather Cleared.");
}

// Sets a Weather box Data
void setWeatherData(TextLayer *layer, char *inBuf, unsigned char bufSize,
                    bool tap) {
  if (DEBUG) APP_LOG(APP_LOG_LEVEL_DEBUG, "setWeatherData");
  if ((tap && tapTrigger) || (!tap && !tapTrigger)) {
    unsigned char confValue = 255;
    char unit[3];
    strcpy(
        unit,
        (conf.weatherTempUnit == 1 || conf.weatherTempUnit == 2 ? "°" : "K"));
    if (inBuf == s_bufferWeatherTop) {
      confValue = tap ? conf.weatherBoxTopTap : conf.weatherBoxTop;
    } else if (inBuf == s_bufferWeatherBottom) {
      confValue = tap ? conf.weatherBoxBottomTap : conf.weatherBoxBottom;
    }

    /*
    if (inBuf == s_bufferWeatherTop)  { bufSize = sizeof(s_bufferWeatherTop);
    confValue = tap ? (conf.infoLeftDataTap > 0 ? conf.infoLeftDataTap :
    conf.infoLeftData) : conf.infoLeftData;} else if (inBuf ==
    s_bufferWeatherBottom) { bufSize = sizeof(s_bufferWeatherBottom); confValue
    = tap ? (conf.infoRightDataTap > 0 ?  conf.infoRightDataTap :
    conf.infoRightData) : conf.infoRightData;}
    */

    switch (confValue) {
      case 0:
        strcpy(inBuf, " ");
        break;
      case 1:
        snprintf(inBuf, bufSize, "%s", weather.location);
        break;
      case 2:
        snprintf(inBuf, bufSize, "Lo %s%s   [ %s%s ]    Hi %s%s",
                 weather.tempMin, unit, weather.tempCur, unit, weather.tempMax,
                 unit);
        break;
      case 3:
      case 4:
        snprintf(inBuf, bufSize, "%s",
                 confValue == 3 ? weather.condDesc : weather.condForecast);
        break;
      case 5:
        snprintf(inBuf, bufSize, "%s                   %s", weather.sunrise,
                 weather.sunset);
        break;
      case 21:
        snprintf(inBuf, bufSize, "Lo %s%s   [ %s%s ]    Hi %s%s\n%s",
                 weather.tempMin, unit, weather.tempCur, unit, weather.tempMax,
                 unit, weather.location);
        break;
      case 23:
      case 24:
        snprintf(inBuf, bufSize, "Lo %s%s   [ %s%s ]    Hi %s%s\n%s",
                 weather.tempMin, unit, weather.tempCur, unit, weather.tempMax,
                 unit,
                 confValue == 23 ? weather.condDesc : weather.condForecast);
        break;
      case 25:
        snprintf(inBuf, bufSize,
                 "Lo %s%s   [ %s%s ]    Hi %s%s\n%s                  %s",
                 weather.tempMin, unit, weather.tempCur, unit, weather.tempMax,
                 unit, weather.sunrise, weather.sunset);
        break;
      case 12:
        snprintf(inBuf, bufSize, "%s\nLo %s%s   [ %s%s ]    Hi %s%s",
                 weather.location, weather.tempMin, unit, weather.tempCur, unit,
                 weather.tempMax, unit);
        break;
      case 13:
      case 14:
        snprintf(inBuf, bufSize, "%s\n%s", weather.location,
                 confValue == 13 ? weather.condDesc : weather.condForecast);
        break;
      case 15:
        snprintf(inBuf, bufSize, "%s\n%s                   %s",
                 weather.location, weather.sunrise, weather.sunset);
        break;
      case 34:
      case 43:
        // if (strcmp(weather.condDesc, weather.condForecast) == 0)
        // snprintf(inBuf, bufSize, "%s", weather.condDesc);
        snprintf(inBuf, bufSize, "%s\n%s",
                 confValue == 34 ? weather.condDesc : weather.condForecast,
                 confValue == 34 ? weather.condForecast : weather.condDesc);
        break;
      default:
        strcpy(inBuf, " ");
        break;
    }

    text_layer_set_text(layer, inBuf);

    GRect frame = layer_get_frame(text_layer_get_layer(layer));
    if ((strlen(inBuf) < 22 && confValue == 1) || strlen(inBuf) < 32) {
      switch (confValue) {
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 15:
          layer_set_frame(
              text_layer_get_layer(layer),
              GRect(frame.origin.x, frame.origin.y + (frame.size.h - 14) / 2,
                    frame.size.w, 14));
          break;
        default:
          layer_set_frame(
              text_layer_get_layer(layer),
              GRect(frame.origin.x, frame.origin.y + (frame.size.h - 28) / 2,
                    frame.size.w, 28));
          break;
      }
    } else {
      layer_set_frame(
          text_layer_get_layer(layer),
          GRect(frame.origin.x, frame.origin.y + (frame.size.h - 28) / 2,
                frame.size.w, 28));
    }

    // Vertical alignment
    // GRect frame = layer_get_frame(text_layer_get_layer(layer));
    // GSize content = text_layer_get_content_size(layer);
    // layer_set_frame(text_layer_get_layer(layer), GRect(frame.origin.x,
    // frame.origin.y + (frame.size.h - content.h) / 2,frame.size.w,
    // content.h)); if (DEBUG) APP_LOG(APP_LOG_LEVEL_DEBUG, "Size: Frame %d/%d,
    // Layer %d/%d. GRect: %d,%d,%d,%d",frame.size.w, frame.size.h, content.w,
    // content.h,frame.origin.x, frame.origin.y + (frame.size.h - content.h - 5)
    // / 2,frame.size.w, content.h);
  }
}

// Ask JS for a weather update
void get_weather() {
  if (conf.enWeather) {
    if (s_jsReady) {
      strcpy(weather.location, "Sending Request...");
      DictionaryIterator *iter;
      app_message_outbox_begin(&iter);
      dict_write_uint8(iter, 0, 0);
      int res = app_message_outbox_send();
      if (res == 0)
        strcpy(weather.location, "Request Sent.");
      else if (res == 8)
        strcpy(weather.location, "Disconnected.");
      else
        strcpy(weather.location, "Error.");
    } else
      APP_LOG(APP_LOG_LEVEL_ERROR, "GetWeather: js connection not ready.");
  } else
    clear_weather();
}

// Save the weather to persistent storage
void save_weather() {
  int ret = persist_write_data(WEATHER_KEY, &weather, sizeof(weather));
  if (DEBUG)
    APP_LOG(APP_LOG_LEVEL_DEBUG, "Config: Persistent Weather Saved: (%d)", ret);
  if (DEBUG)
    APP_LOG(APP_LOG_LEVEL_DEBUG, "Weather: Saved info with timestamp [%lu]",
            weather.timeStamp);
}

// Load weather from persistent storage and check it's not too old.
void load_weather() {
  strcpy(weather.location, "Loading Saved Weather");
  if (conf.enWeather) {
    int ret = persist_read_data(WEATHER_KEY, &weather, sizeof(weather));
    if (DEBUG)
      APP_LOG(APP_LOG_LEVEL_DEBUG, "Config: Persistent Weather Loaded: (%d)",
              ret);
    APP_LOG(
        APP_LOG_LEVEL_INFO,
        "Weather: loaded (%d), ts: [%lu], timeNow: [%lu], age: [%lu] seconds",
        ret, weather.timeStamp, time(NULL), time(NULL) - weather.timeStamp);

    if (((time(NULL) - weather.timeStamp) >
         (conf.weatherUpdateRate < 30 ? (conf.weatherUpdateRate * 3600) * 4
                                      : (conf.weatherUpdateRate * 60) * 4)) ||
        weather.provider != conf.weatherProvider) {
      APP_LOG(APP_LOG_LEVEL_INFO, "Weather: data too old, clearing. ");
      // APP_LOG(APP_LOG_LEVEL_INFO, "Weather: (wp: [%d], cwp: [%d], ts: [%lu],
      // timeNow: [%lu], age: [%lu] seconds)", weather.provider,
      // conf.weatherProvider, weather.timeStamp, time(NULL),
      // time(NULL)-weather.timeStamp);
      clear_weather();
    }
  } else
    clear_weather();
}
