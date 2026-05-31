#include "appmessage.h"

#include <cstdio>
#include <cstdlib>

#include "debug.h"
#include "global.h"
#include "infoslot.h"
#include "mainwindow.h"
#include "settings.h"
#include "weather.h"

AppMessage::AppMessage(MainWindow &window) : window_(window) {
  app_message_set_context(this);
  app_message_register_inbox_received(AppMessage::HandleInboxReceived);
  app_message_register_inbox_dropped(AppMessage::HandleInboxDropped);
  app_message_register_outbox_failed(AppMessage::HandleOutboxFailed);
  app_message_register_outbox_sent(AppMessage::HandleOutboxSent);
  app_message_open(768, 64);
}

AppMessage::~AppMessage() {
  app_message_deregister_callbacks();
  app_message_set_context(NULL);
}

void AppMessage::HandleInboxReceived(DictionaryIterator *iterator,
                                     void *context) {
  if (context != NULL) {
    (reinterpret_cast<AppMessage *>(context))->OnInboxReceived(iterator);
  }
}

void AppMessage::HandleInboxDropped(AppMessageResult reason, void *context) {
  if (context != NULL) {
    (reinterpret_cast<AppMessage *>(context))->OnInboxDropped(reason);
  }
}

void AppMessage::HandleOutboxSent(DictionaryIterator *iterator, void *context) {
  if (context != NULL) {
    (reinterpret_cast<AppMessage *>(context))->OnOutboxSent(iterator);
  }
}

void AppMessage::HandleOutboxFailed(DictionaryIterator *iterator,
                                    AppMessageResult reason, void *context) {
  if (context != NULL) {
    (reinterpret_cast<AppMessage *>(context))->OnOutboxFailed(iterator, reason);
  }
}

void AppMessage::OnInboxReceived(DictionaryIterator *iter) {
#if DEBUG
  APP_LOG(APP_LOG_LEVEL_DEBUG, "Received js Data, Reading");
#endif

  // Check if it was the jsReady confirmation
  Tuple *t_jsReady = dict_find(iter, MESSAGE_KEY_jsReady);
  if (t_jsReady && !s_jsReady) {
    APP_LOG(APP_LOG_LEVEL_INFO, "jsReady received.");
    s_jsReady = t_jsReady->value->int32 == 1;
    if (conf.enWeather) get_weather();
  } else {
    // Check for weather data tuples

    Tuple *t_weather[17];
    for (int i = 0; i <= 16; i++) {
      t_weather[i] = dict_find(iter, MESSAGE_KEY_jsWeatherData + i);
    }

    // weather data is available, save it
    if (t_weather[13]) weather.provider = atoi(t_weather[13]->value->cstring);
    if (weather.provider != 0 && t_weather[12]) {
      APP_LOG(APP_LOG_LEVEL_INFO, "Received Weather data.");

      // Reset the retry
      weather.retryCount = 0;
      weather.retryTimer = 0;

      snprintf(weather.tempCur, sizeof(weather.tempCur), "%s",
               t_weather[1]->value->cstring);
      snprintf(weather.tempMin, sizeof(weather.tempMin), "%s",
               t_weather[2]->value->cstring);
      snprintf(weather.tempMax, sizeof(weather.tempMax), "%s",
               t_weather[3]->value->cstring);
      snprintf(weather.sunrise, sizeof(weather.sunrise), "%s",
               t_weather[7]->value->cstring);
      snprintf(weather.sunset, sizeof(weather.sunset), "%s",
               t_weather[8]->value->cstring);
      snprintf(weather.condMain, sizeof(weather.condMain), "%s",
               t_weather[15]->value->cstring);
      snprintf(weather.condDesc, sizeof(weather.condDesc), "%s",
               t_weather[16]->value->cstring);
      snprintf(weather.condForecast, sizeof(weather.condForecast), "%s",
               t_weather[14]->value->cstring);
      snprintf(weather.location, sizeof(weather.location), "%s",
               t_weather[12]->value->cstring);
      weather.timeStamp = time(NULL);
      APP_LOG(APP_LOG_LEVEL_INFO, "Location: %s, Forecast %s, Provider: %d",
              weather.location, weather.condForecast, weather.provider);
      save_weather();
      update_fourSlot(false);
    } else if (weather.provider == 0 && t_weather[12]) {
      // Error happened.
      snprintf(weather.location, sizeof(weather.location), "%s",
               t_weather[12]->value->cstring);

      weather.retryTimer = weather.retryTimer + weather.retryCount;
      weather.retryCount++;
      APP_LOG(APP_LOG_LEVEL_ERROR, "Weather Error: %s, Count: %d, Timer: %d",
              weather.location, weather.retryCount, weather.retryTimer);
      update_fourSlot(false);
    } else {
      APP_LOG(APP_LOG_LEVEL_INFO, "Received Config data.");
      // Must have been config settings then :)

      // Colour config
      Tuple *t_cConfig[5];
      for (int i = 0; i < 5; i++) {
        t_cConfig[i] = dict_find(iter, MESSAGE_KEY_Color + i);
      }
      if (t_cConfig[0])
        conf.bgColor = GColorFromHEX(t_cConfig[0]->value->int32);
      if (t_cConfig[1])
        conf.bgTextColor = GColorFromHEX(t_cConfig[1]->value->int32);
      if (t_cConfig[1])
        conf.bgBrandColor = GColorFromHEX(t_cConfig[1]->value->int32);
      if (t_cConfig[2])
        conf.displayColor = GColorFromHEX(t_cConfig[2]->value->int32);
      if (t_cConfig[3])
        conf.displayTextColor = GColorFromHEX(t_cConfig[3]->value->int32);
      if (t_cConfig[4])
        conf.displayBorderColor = GColorFromHEX(t_cConfig[4]->value->int32);

      // Weather Config t_wConfig[]
      Tuple *t_wConfig[10];
      for (int i = 0; i < 10; i++) {
        if (dict_find(iter, MESSAGE_KEY_wConf + i) != NULL) {
          t_wConfig[i] = dict_find(iter, MESSAGE_KEY_wConf + i);
        }
      }
      if (t_wConfig[0]) {
      };

      if (t_wConfig[0])
        conf.weatherProvider = atoi(t_wConfig[0]->value->cstring);
      if (t_wConfig[1])
        conf.weatherTempUnit = atoi(t_wConfig[1]->value->cstring);
      if (t_wConfig[3])
        conf.weatherUpdateRate = atoi(t_wConfig[3]->value->cstring);
      if (t_wConfig[4])
        conf.weatherDayNight = atoi(t_wConfig[4]->value->cstring);

      if (t_wConfig[6])
        conf.weatherBoxTop =
            WeatherDataSource{atoi(t_wConfig[6]->value->cstring)};
      if (t_wConfig[7])
        conf.weatherBoxBottom =
            WeatherDataSource{atoi(t_wConfig[7]->value->cstring)};
      if (t_wConfig[8])
        conf.weatherBoxTopTap =
            WeatherDataSource{atoi(t_wConfig[8]->value->cstring)};
      if (t_wConfig[9])
        conf.weatherBoxBottomTap =
            WeatherDataSource{atoi(t_wConfig[9]->value->cstring)};

      // Configuration

      // Vibration Settings
      Tuple *t_vConfig[5];
      for (int i = 0; i < 5; i++) {
        t_vConfig[i] = dict_find(iter, MESSAGE_KEY_VibeConf + i);
      }
      if (t_vConfig[0]) conf.btDCVibe = atoi(t_vConfig[0]->value->cstring);
      if (t_vConfig[1]) conf.btConVibe = atoi(t_vConfig[1]->value->cstring);
      if (t_vConfig[2]) conf.hourVibe = atoi(t_vConfig[2]->value->cstring);
      if (t_vConfig[3]) conf.vibeStrength = t_vConfig[3]->value->int32;

      // Other Misc settings
      Tuple *t_miscConfig[10];
      t_miscConfig[0] = dict_find(iter, MESSAGE_KEY_enHealth);
      if (t_miscConfig[0]) conf.enHealth = t_miscConfig[0]->value->int32 == 1;
      t_miscConfig[1] = dict_find(iter, MESSAGE_KEY_enWeather);
      if (t_miscConfig[1]) conf.enWeather = t_miscConfig[1]->value->int32 == 1;
      t_miscConfig[2] = dict_find(iter, MESSAGE_KEY_TapDuration);
      if (t_miscConfig[2]) conf.tapDuration = t_miscConfig[2]->value->int32;

      t_miscConfig[3] = dict_find(iter, MESSAGE_KEY_showZero);
      if (t_miscConfig[3]) conf.showZero = t_miscConfig[3]->value->int32 == 1;
      t_miscConfig[4] = dict_find(iter, MESSAGE_KEY_mainTimeStyle);
      if (t_miscConfig[4])
        conf.mainTimeStyle = atoi(t_miscConfig[4]->value->cstring);
      t_miscConfig[5] = dict_find(iter, MESSAGE_KEY_dateStyle);
      if (t_miscConfig[5])
        conf.dateStyle = atoi(t_miscConfig[5]->value->cstring);

      t_miscConfig[6] = dict_find(iter, MESSAGE_KEY_FourConf + 1);
      if (t_miscConfig[6])
        conf.fourData =
            RegularDataSource{atoi(t_miscConfig[6]->value->cstring)};
      t_miscConfig[7] = dict_find(iter, MESSAGE_KEY_FourConf + 2);
      if (t_miscConfig[7])
        conf.fourDataTap =
            RegularDataSource{atoi(t_miscConfig[7]->value->cstring)};
      t_miscConfig[8] = dict_find(iter, MESSAGE_KEY_FourConf);
      if (t_miscConfig[8]) conf.fourCaps = t_miscConfig[8]->value->int32 == 1;

      // InfoBar Settings
      Tuple *t_ibConfig[6];
      for (int i = 0; i < 6; i++) {
        t_ibConfig[i] = dict_find(iter, MESSAGE_KEY_InfoBarConf + i);
      }
      if (t_ibConfig[0])
        conf.infoLeftStyle = atoi(t_ibConfig[0]->value->cstring);
      if (t_ibConfig[1])
        conf.infoLeftData =
            RegularDataSource{atoi(t_ibConfig[1]->value->cstring)};
      if (t_ibConfig[2])
        conf.infoLeftDataTap =
            RegularDataSource{atoi(t_ibConfig[2]->value->cstring)};
      if (t_ibConfig[3])
        conf.infoRightStyle = atoi(t_ibConfig[3]->value->cstring);
      if (t_ibConfig[4])
        conf.infoRightData =
            RegularDataSource{atoi(t_ibConfig[4]->value->cstring)};
      if (t_ibConfig[5])
        conf.infoRightDataTap =
            RegularDataSource{atoi(t_ibConfig[5]->value->cstring)};

      // Bottom Bar settings
      Tuple *t_bbConfig[5];
      for (int i = 0; i < 5; i++) {
        t_bbConfig[i] = dict_find(iter, MESSAGE_KEY_BottomBarConf + i);
      }

      if (t_bbConfig[0]) conf.bottomStyle = atoi(t_bbConfig[0]->value->cstring);
      if (t_bbConfig[1])
        conf.bottomLeftData =
            RegularDataSource{atoi(t_bbConfig[1]->value->cstring)};
      if (t_bbConfig[2])
        conf.bottomLeftDataTap =
            RegularDataSource{atoi(t_bbConfig[2]->value->cstring)};
      if (t_bbConfig[3])
        conf.bottomRightData =
            RegularDataSource{atoi(t_bbConfig[3]->value->cstring)};
      if (t_bbConfig[4])
        conf.bottomRightDataTap =
            RegularDataSource{atoi(t_bbConfig[4]->value->cstring)};

      // Branding settings
      Tuple *t_bConfig[7];
      for (int i = 0; i < 7; i++) {
        t_bConfig[i] = dict_find(iter, MESSAGE_KEY_bConf + i);
      }
      if (t_bConfig[0]) conf.brandingLogo = atoi(t_bConfig[0]->value->cstring);
      if (t_bConfig[1]) conf.brandingTop = atoi(t_bConfig[1]->value->cstring);
      if (t_bConfig[2])
        conf.brandingBottom = atoi(t_bConfig[2]->value->cstring);
      if (t_bConfig[3]) conf.toggleBold = t_bConfig[3]->value->int32 == 1;
      if (t_bConfig[4]) conf.brandingLabel = t_bConfig[4]->value->int32 == 1;
      if (t_bConfig[5]) conf.brandingStyle = atoi(t_bConfig[5]->value->cstring);
      if (t_bConfig[6]) conf.batteryStyle = atoi(t_bConfig[6]->value->cstring);

      conf.save();
      window_stack_pop_all(true);
      window_.Show();
    }
  }
}

void AppMessage::OnInboxDropped(AppMessageResult reason) {
  APP_LOG(APP_LOG_LEVEL_ERROR, "Message dropped! [%d]", reason);
}

void AppMessage::OnOutboxSent(DictionaryIterator *iterator) {
  APP_LOG(APP_LOG_LEVEL_INFO, "Outbox send success!");
}

void AppMessage::OnOutboxFailed(DictionaryIterator *iterator,
                                AppMessageResult reason) {
  APP_LOG(APP_LOG_LEVEL_ERROR, "Outbox send failed! [%d]", reason);
}
