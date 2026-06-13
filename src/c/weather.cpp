#include "weather.h"

#include "debug.h"
#include "global.h"
#include "mainwindow.h"
#include "settings.h"

WeatherData weather;

uint32_t WeatherData::MessageKey::CurrentTemperature =
    MESSAGE_KEY_jsWeatherData + 1;
uint32_t WeatherData::MessageKey::MinTemperature =
    MESSAGE_KEY_jsWeatherData + 2;
uint32_t WeatherData::MessageKey::MaxTemperature =
    MESSAGE_KEY_jsWeatherData + 3;
uint32_t WeatherData::MessageKey::SunriseTime = MESSAGE_KEY_jsWeatherData + 7;
uint32_t WeatherData::MessageKey::SunsetTime = MESSAGE_KEY_jsWeatherData + 8;
uint32_t WeatherData::MessageKey::Location = MESSAGE_KEY_jsWeatherData + 12;
uint32_t WeatherData::MessageKey::Provider = MESSAGE_KEY_jsWeatherData + 13;
uint32_t WeatherData::MessageKey::ForecastConditions =
    MESSAGE_KEY_jsWeatherData + 14;
uint32_t WeatherData::MessageKey::MainConditions =
    MESSAGE_KEY_jsWeatherData + 15;  // value is unused
uint32_t WeatherData::MessageKey::CurrentConditions =
    MESSAGE_KEY_jsWeatherData + 16;

Weather::Weather(Settings &settings) : weather_(weather), settings_(settings) {
  InitMessageKeys();
  settings_.Subscribe(this);
}

Weather::~Weather() { settings_.Unsubscribe(this); }

void Weather::InitMessageKeys() {
  if (WeatherData::MessageKey::Provider != 0) return;
  WeatherData::MessageKey::CurrentTemperature = MESSAGE_KEY_jsWeatherData + 1;
  WeatherData::MessageKey::MinTemperature = MESSAGE_KEY_jsWeatherData + 2;
  WeatherData::MessageKey::MaxTemperature = MESSAGE_KEY_jsWeatherData + 3;
  WeatherData::MessageKey::SunriseTime = MESSAGE_KEY_jsWeatherData + 7;
  WeatherData::MessageKey::SunsetTime = MESSAGE_KEY_jsWeatherData + 8;
  WeatherData::MessageKey::Location = MESSAGE_KEY_jsWeatherData + 12;
  WeatherData::MessageKey::Provider = MESSAGE_KEY_jsWeatherData + 13;
  WeatherData::MessageKey::ForecastConditions = MESSAGE_KEY_jsWeatherData + 14;
  WeatherData::MessageKey::MainConditions = MESSAGE_KEY_jsWeatherData + 15;
  WeatherData::MessageKey::CurrentConditions = MESSAGE_KEY_jsWeatherData + 16;
}

// Clear weather persistent weather data.
void WeatherData::reset() {
  provider = 0;
  timeStamp = 0;
  strcpy(tempCur, "");
  strcpy(tempMin, "");
  strcpy(tempMax, "");
  strcpy(sunset, "");
  strcpy(sunrise, "");
  strcpy(location, conf.enWeather ? "No data." : "Disabled.");
  strcpy(condMain, "");
  strcpy(condDesc, "");
  strcpy(condForecast, "");

  retryTimer = 0;
  retryCount = 0;

  DEBUG_LOG("Weather: Weather Cleared.");
}

// Sets a Weather box Data
void setWeatherData(TextLayer *layer, char *inBuf, unsigned char bufSize,
                    bool tap) {
  DEBUG_LOG("setWeatherData");
  if ((tap && tapTrigger) || (!tap && !tapTrigger)) {
    WeatherDataSource confValue = WeatherDataSource::Blank;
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
      case WeatherDataSource::Disabled:
        strcpy(inBuf, " ");
        break;
      case WeatherDataSource::Location:
        snprintf(inBuf, bufSize, "%s", weather.location);
        break;
      case WeatherDataSource::Temperatures:
        snprintf(inBuf, bufSize, "Lo %s%s   [ %s%s ]    Hi %s%s",
                 weather.tempMin, unit, weather.tempCur, unit, weather.tempMax,
                 unit);
        break;
      case WeatherDataSource::CurrentWeather:
      case WeatherDataSource::ForecastWeather:
        snprintf(inBuf, bufSize, "%s",
                 confValue == WeatherDataSource::CurrentWeather
                     ? weather.condDesc
                     : weather.condForecast);
        break;
      case WeatherDataSource::SunriseSunsetTimes:
        snprintf(inBuf, bufSize, "%s                   %s", weather.sunrise,
                 weather.sunset);
        break;
      case WeatherDataSource::TempsAndLocation:
        snprintf(inBuf, bufSize, "Lo %s%s   [ %s%s ]    Hi %s%s\n%s",
                 weather.tempMin, unit, weather.tempCur, unit, weather.tempMax,
                 unit, weather.location);
        break;
      case WeatherDataSource::TempsAndCurrentWeather:
      case WeatherDataSource::TempsAndForecastWeather:
        snprintf(inBuf, bufSize, "Lo %s%s   [ %s%s ]    Hi %s%s\n%s",
                 weather.tempMin, unit, weather.tempCur, unit, weather.tempMax,
                 unit,
                 confValue == WeatherDataSource::TempsAndCurrentWeather
                     ? weather.condDesc
                     : weather.condForecast);
        break;
      case WeatherDataSource::TempsAndSunriseSunsetTimes:
        snprintf(inBuf, bufSize,
                 "Lo %s%s   [ %s%s ]    Hi %s%s\n%s                  %s",
                 weather.tempMin, unit, weather.tempCur, unit, weather.tempMax,
                 unit, weather.sunrise, weather.sunset);
        break;
      case WeatherDataSource::LocationAndTemps:
        snprintf(inBuf, bufSize, "%s\nLo %s%s   [ %s%s ]    Hi %s%s",
                 weather.location, weather.tempMin, unit, weather.tempCur, unit,
                 weather.tempMax, unit);
        break;
      case WeatherDataSource::LocationAndCurrentWeather:
      case WeatherDataSource::LocationAndForecastWeather:
        snprintf(inBuf, bufSize, "%s\n%s", weather.location,
                 confValue == WeatherDataSource::LocationAndCurrentWeather
                     ? weather.condDesc
                     : weather.condForecast);
        break;
      case WeatherDataSource::LocationAndSunriseSunsetTimes:
        snprintf(inBuf, bufSize, "%s\n%s                   %s",
                 weather.location, weather.sunrise, weather.sunset);
        break;
      case WeatherDataSource::CurrentWeatherAndForecastWeather:
      case WeatherDataSource::ForecastWeatherAndCurrentWeather:
        // if (strcmp(weather.condDesc, weather.condForecast) == 0)
        // snprintf(inBuf, bufSize, "%s", weather.condDesc);
        snprintf(
            inBuf, bufSize, "%s\n%s",
            confValue == WeatherDataSource::CurrentWeatherAndForecastWeather
                ? weather.condDesc
                : weather.condForecast,
            confValue == WeatherDataSource::CurrentWeatherAndForecastWeather
                ? weather.condForecast
                : weather.condDesc);
        break;
      default:
        strcpy(inBuf, " ");
        break;
    }

    text_layer_set_text(layer, inBuf);

    GRect frame = layer_get_frame(text_layer_get_layer(layer));
    if ((strlen(inBuf) < 22 && confValue == WeatherDataSource::Location) ||
        strlen(inBuf) < 32) {
      switch (confValue) {
        case WeatherDataSource::Location:
        case WeatherDataSource::Temperatures:
        case WeatherDataSource::CurrentWeather:
        case WeatherDataSource::ForecastWeather:
        case WeatherDataSource::SunriseSunsetTimes:
        case WeatherDataSource::LocationAndSunriseSunsetTimes:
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
    // content.h)); DEBUG_LOG("Size: Frame %d/%d,
    // Layer %d/%d. GRect: %d,%d,%d,%d",frame.size.w, frame.size.h, content.w,
    // content.h,frame.origin.x, frame.origin.y + (frame.size.h - content.h - 5)
    // / 2,frame.size.w, content.h);
  }
}

// Ask JS for a weather update
void Weather::RequestUpdate() {
  if (settings_.data().enWeather) {
    if (phone_ready_) {
      strcpy(weather_.location, "Sending Request...");
      DictionaryIterator *iter;
      app_message_outbox_begin(&iter);
      dict_write_uint8(iter, 0, 0);
      int res = app_message_outbox_send();
      if (res == 0)
        strcpy(weather_.location, "Request Sent.");
      else if (res == 8)
        strcpy(weather_.location, "Disconnected.");
      else
        strcpy(weather_.location, "Error.");
    } else
      APP_LOG(APP_LOG_LEVEL_ERROR, "GetWeather: js connection not ready.");
  } else
    reset();
}

// Save the weather to persistent storage
status_t WeatherData::save() {
  status_t ret = persist_write_data(WEATHER_KEY, this, sizeof(WeatherData));
  DEBUG_LOG("Config: Persistent Weather Saved: (%d)", ret);
  DEBUG_LOG("Weather: Saved info with timestamp [%lu]", timeStamp);
  return ret;
}

// Load weather from persistent storage and check it's not too old.
status_t WeatherData::load(Settings &conf) {
  strncpy(location, "Loading Saved Weather", sizeof(location));
  if (conf.data().enWeather) {
    int ret = persist_read_data(WEATHER_KEY, this, sizeof(WeatherData));
    DEBUG_LOG("Config: Persistent Weather Loaded: (%d)", ret);
    APP_LOG(
        APP_LOG_LEVEL_INFO,
        "Weather: loaded (%d), ts: [%lu], timeNow: [%lu], age: [%lu] seconds",
        ret, timeStamp, time(NULL), time(NULL) - timeStamp);

    const auto age = time(NULL) - timeStamp;
    if (age > conf.WeatherUpdateInterval() * 4 ||
        provider != conf.data().weatherProvider) {
      APP_LOG(APP_LOG_LEVEL_INFO, "Weather: data too old, clearing. ");
      // APP_LOG(APP_LOG_LEVEL_INFO, "Weather: (wp: [%d], cwp: [%d], ts: [%lu],
      // timeNow: [%lu], age: [%lu] seconds)", weather.provider,
      // conf.weatherProvider, weather.timeStamp, time(NULL),
      // time(NULL)-weather.timeStamp);
      reset();
    }
    return S_SUCCESS;
  } else {
    reset();
    return S_NO_ACTION_REQUIRED;
  }
}

void actualCopyStringValue(char *dst, const KVPair &kv, uint16_t dstLen) {
  auto v = kv.StringValue();
  if (!v) return;
  strncpy(dst, v.value(), std::min(dstLen, kv.Length()));
  dst[dstLen - 1] = '\0';
}

template <typename T, std::size_t N>
constexpr std::size_t arraySize(T (&)[N]) noexcept {
  return N;
}

template <typename S>
inline void copyStringValue(S &dst, const KVPair &kv) {
  actualCopyStringValue(dst, kv, arraySize(dst));
}

bool Weather::ProcessMessage(Dict *dict) {
  DEBUG_LOG("Weather::ProcessMessage");
  auto kv = dict->Find(WeatherData::MessageKey::Provider);
  if (!kv) return false;
  auto v = kv->ToUint();
  if (!v)
    return false;  // tuple is present, but we can't parse the value into a
                   // number

  auto status = v.value();
  if (status == 0) {
    // Error message.
    auto kv = dict->Find(WeatherData::MessageKey::Location);
    if (kv && kv->Type() == KVPair::String) {
      // Extra `if (kv)` is needed to elide the branch
      // throwing bad access exception.
      if (kv) copyStringValue(weather_.location, kv.value());

      weather_.retryTimer += weather_.retryCount;
      weather_.retryCount++;
      APP_LOG(APP_LOG_LEVEL_ERROR, "Weather Error: %s, Count: %d, Timer: %d",
              weather_.location, weather_.retryCount, weather_.retryTimer);
      if (globalWindow != NULL) {
        globalWindow->update_fourSlot(false);
      }
    }
    return true;
  }

  APP_LOG(APP_LOG_LEVEL_INFO, "Received Weather data.");
  weather_.retryCount = 0;
  weather_.retryTimer = 0;

  for (const auto &kv : *dict) {
    if (kv.Key() == WeatherData::MessageKey::Provider) {
      if (auto v = kv.ToUint()) {
        weather_.provider = v.value();
      }
    } else if (kv.Key() == WeatherData::MessageKey::CurrentTemperature) {
      copyStringValue(weather_.tempCur, kv);
    } else if (kv.Key() == WeatherData::MessageKey::MinTemperature) {
      copyStringValue(weather_.tempMin, kv);
    } else if (kv.Key() == WeatherData::MessageKey::MaxTemperature) {
      copyStringValue(weather_.tempMax, kv);
    } else if (kv.Key() == WeatherData::MessageKey::SunriseTime) {
      copyStringValue(weather_.sunrise, kv);
    } else if (kv.Key() == WeatherData::MessageKey::SunsetTime) {
      copyStringValue(weather_.sunset, kv);
    } else if (kv.Key() == WeatherData::MessageKey::MainConditions) {
      copyStringValue(weather_.condMain, kv);
    } else if (kv.Key() == WeatherData::MessageKey::CurrentConditions) {
      copyStringValue(weather_.condDesc, kv);
    } else if (kv.Key() == WeatherData::MessageKey::ForecastConditions) {
      copyStringValue(weather_.condForecast, kv);
    } else if (kv.Key() == WeatherData::MessageKey::Location) {
      copyStringValue(weather_.location, kv);
    }
  }

  weather_.timeStamp = time(NULL);
  APP_LOG(APP_LOG_LEVEL_INFO, "Location: %s, Forecast %s, Provider: %d",
          weather_.location, weather_.condForecast, weather_.provider);
  save();
  if (globalWindow != NULL) {
    globalWindow->update_fourSlot(false);
  }

  return true;
}

bool Weather::stale() const {
  if (weather_.provider != settings_.data().weatherProvider) {
    return true;
  }
  return (time(NULL) - weather_.timeStamp) > settings_.WeatherUpdateInterval();
}

void Weather::SettingsChanged() { RequestUpdate(); }

void Weather::PhoneReady() {
  phone_ready_ = true;
  if (settings_.data().enWeather && stale()) {
    RequestUpdate();
  }
}
