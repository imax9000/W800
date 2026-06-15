#include "weather.h"

#include "debug.h"
#include "global.h"
#include "mainwindow.h"
#include "settings.h"

WeatherData weather;

uint32_t WeatherData::MessageKey::CurrentTemperature;
uint32_t WeatherData::MessageKey::MinTemperature;
uint32_t WeatherData::MessageKey::MaxTemperature;
uint32_t WeatherData::MessageKey::SunriseTime;
uint32_t WeatherData::MessageKey::SunsetTime;
uint32_t WeatherData::MessageKey::Location;
uint32_t WeatherData::MessageKey::Provider;
uint32_t WeatherData::MessageKey::ForecastConditions;
uint32_t WeatherData::MessageKey::MainConditions;  // value is unused
uint32_t WeatherData::MessageKey::CurrentConditions;

Weather::Weather(Settings &settings)
    : weather_(weather), settings_(settings), retry_count_(weather.retryCount) {
  InitMessageKeys();
  settings_.Subscribe(this);
  weather_.load(settings_);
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

      OnErrorResponse();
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

  OnSuccessfulUpdate(time(NULL));
  save();

  return true;
}

bool Weather::stale() const {
  if (weather_.provider != settings_.data().weatherProvider) {
    return true;
  }
  return (time(NULL) - weather_.timeStamp) > update_interval_;
}

void Weather::SettingsChanged() {
  if (update_interval_ != settings_.WeatherUpdateInterval()) {
    DEBUG_LOG(
        "Weather update interval changed from %d to %d, resetting update FSM "
        "state",
        update_interval_, settings_.WeatherUpdateInterval());
    ResetUpdateState();
  } else if (weather_.provider != settings_.data().weatherProvider) {
    DEBUG_LOG(
        "Configured data provider is different from what we have stored (if "
        "any): %d vs. %d, resetting update FSM state",
        settings_.data().weatherProvider, weather_.provider);
    ResetUpdateState();
  } else {
    // If the update interval did not change and selected data provider is still
    // the same - just let update FSM to do its thing.
  }
}

void Weather::PhoneReady() {
  phone_ready_ = true;
  if (settings_.data().enWeather) {
    ResetUpdateState();  // will send update request quickly if it is needed
  }
}

void Weather::ResetUpdateState() {
  if (update_timer_ != NULL) {
    app_timer_cancel(update_timer_);
    update_timer_ = NULL;
  }
  update_interval_ = settings_.WeatherUpdateInterval();
  retry_count_ = 0;
  update_state_ = Init;
  OnRequestTimer();
}

int32_t Weather::RetryBackoffTime(int retry_count) {
  // In the original code retry delay was increasing by one minute for every
  // failed attempt.
  return 60 * retry_count;
}

void Weather::TimerCallback(void *p) {
  if (p != NULL) {
    auto w = reinterpret_cast<Weather *>(p);
    w->update_timer_ = NULL;  // don't try to cancel an elapsed timer
    w->OnRequestTimer();
  }
}

void Weather::OnRequestTimer() {
  switch (update_state_) {
    case Init: {
      const auto delay = SecondsUntilNextUpdate();
      if (update_timer_ != NULL) app_timer_cancel(update_timer_);
      update_timer_ =
          app_timer_register(delay * 1000, Weather::TimerCallback, this);
      DEBUG_LOG(
          "Weather update FSM initialized, next request scheduled in %d "
          "seconds",
          delay);
      update_state_ = WaitingToSendScheduledRequest;
      break;
    }

    case WaitingToSendScheduledRequest:
      DEBUG_LOG("Weather Weather Update:  %lu > %d, try %d",
                time(NULL) - weather_.timeStamp, update_interval_,
                retry_count_);

      RequestUpdate();

      if (update_timer_ != NULL) app_timer_cancel(update_timer_);
      update_timer_ = app_timer_register(kRequestTimeout * 1000,
                                         Weather::TimerCallback, this);
      update_state_ = WaitingForResponse;
      break;

    case WaitingForResponse:
      // Request timeout, treat as an error.

      // XXX: maybe find a better way to propagate error message.
      strncpy(weather_.location, "Request timeout", sizeof(weather_.location));

      OnErrorResponse();
      break;
  }
}

void Weather::OnErrorResponse() {
  retry_count_++;

  switch (update_state_) {
    case WaitingForResponse:
      APP_LOG(APP_LOG_LEVEL_ERROR, "Weather Error: %s, Count: %d",
              weather_.location, retry_count_);

      if (update_timer_ != NULL) app_timer_cancel(update_timer_);
      update_timer_ = app_timer_register(RetryBackoffTime(retry_count_) * 1000,
                                         Weather::TimerCallback, this);
      update_state_ = WaitingToSendScheduledRequest;
      break;
    case WaitingToSendScheduledRequest:
      // Ignore, we've already scheduled the next attempt.
    case Init:
      // This shouldn't happen, but lets just ignore it.
      break;
  }

  NotifySubscribers();
}

void Weather::OnSuccessfulUpdate(unsigned long ts) {
  // Regardless of what state we're in, receiving a fresh data means we're back
  // on track.

  retry_count_ = 0;
  weather_.retryTimer = 0;
  weather_.timeStamp = ts;

  APP_LOG(APP_LOG_LEVEL_INFO, "Location: %s, Forecast %s, Provider: %d",
          weather_.location, weather_.condForecast, weather_.provider);

  if (update_timer_ != NULL) app_timer_cancel(update_timer_);
  update_timer_ = app_timer_register(SecondsUntilNextUpdate() * 1000,
                                     Weather::TimerCallback, this);
  update_state_ = WaitingToSendScheduledRequest;

  NotifySubscribers();
}

int32_t Weather::SecondsUntilNextUpdate() const {
  // stale() also checks if the provider has changed in the settings, so if it
  // returns true - update ASAP.
  if (stale()) return 0;

  const auto age = (long long)weather_.timeStamp - time(NULL);
  const auto result = update_interval_ - age;
  if (result < 0) return 0;
  return result;
}

void Weather::Subscribe(Subscriber *sub) { subscribers_.push_back(sub); }

void Weather::Unsubscribe(Subscriber *sub) { subscribers_.del(sub); }

void Weather::NotifySubscribers() {
  for (auto &sub : subscribers_) {
    sub->WeatherUpdated();
  }
}
