#include "settings.h"

#include "debug.h"
#include "global.h"
#include "infoslot.h"
#include "weather.h"

ClaySettings conf;

void ClaySettings::reset() {
  this->version = VERSION;

  this->bgColor = GColorBlack;
  this->displayColor = GColorWhite;
  this->displayTextColor = GColorBlack;
  this->displayBorderColor = GColorBlack;
  this->bgTextColor = GColorWhite;
  this->bgBrandColor = GColorWhite;

  this->btDCVibe = 0;
  this->btConVibe = 0;
  this->hourVibe = 0;
  this->vibeStrength = 3;
  this->enHealth = 1;
  this->enWeather = 1;
  this->tapDuration = 3;
  this->showZero = 1;
  this->mainTimeStyle = 2;
  this->dateStyle = 2;
  this->brandingStyle = 1;
  this->brandingLogo = 1;
  this->brandingTop = 1;
  this->brandingBottom = 2;
  this->toggleBold = 1;
  this->brandingLabel = 1;
  this->fourCaps = 1;
  this->fourData = RegularDataSource::DayOfWeek;
  this->fourDataTap = RegularDataSource::WeatherCurrentTemperature;
  this->infoLeftStyle = 1;
  this->infoRightStyle = 1;
  this->infoLeftData = RegularDataSource::Steps;
  this->infoRightData = RegularDataSource::Heartrate;
  this->infoLeftDataTap = RegularDataSource::Disabled;
  this->infoRightDataTap = RegularDataSource::Disabled;
  this->bottomStyle = 2;
  this->bottomLeftData = RegularDataSource::Year;
  this->bottomRightData = RegularDataSource::Date;
  this->bottomLeftDataTap = RegularDataSource::Disabled;
  this->bottomRightDataTap = RegularDataSource::Disabled;
  this->weatherProvider = 1;
  this->weatherTempUnit = 1;
  this->weatherUpdateRate = 30;
  this->weatherBoxTop = WeatherDataSource::Disabled;
  this->weatherBoxBottom = WeatherDataSource::Disabled;
  this->weatherBoxTopTap = WeatherDataSource::LocationAndCurrentWeather;
  this->weatherBoxBottomTap = WeatherDataSource::TempsAndSunriseSunsetTimes;
  this->weatherDayNight = 15;
  strcpy(this->locationString, "");
  strcpy(this->wuKeyString, "");
  strcpy(this->owmKeyString, "");
  this->batteryStyle = 0;

#if defined(PBL_PLATFORM_APLITE)
  this->enHealth = 0;
  this->infoLeftData = RegularDataSource::CurrentConditions;
  this->infoRightData = RegularDataSource::CurrentConditions;
#endif

  if (DEBUG) APP_LOG(APP_LOG_LEVEL_DEBUG, "Default settings loaded.");
}

status_t ClaySettings::load() {
  // Load the default settings
  conf.reset();
  // Read settings from persistent storage, if they exist
  int ret = persist_read_data(SETTINGS_KEY, &conf, sizeof(conf));
#if DEBUG
  APP_LOG(APP_LOG_LEVEL_DEBUG, "Config: Persistent Settings Loaded (%d)", ret);
#endif
  if (ret == E_DOES_NOT_EXIST) {
    return ret;
  }

  // reset if the settings are not for the current version
  if (conf.version != VERSION) {
    APP_LOG(APP_LOG_LEVEL_INFO,
            "Config: Config from old version, clearing (sorry!)");
    conf.reset();
    return E_ERROR;
  }
  return S_SUCCESS;
}

status_t ClaySettings::save() {
  int ret = persist_write_data(SETTINGS_KEY, &conf, sizeof(conf));
#if DEBUG
  APP_LOG(APP_LOG_LEVEL_DEBUG, "Config: Persistent Settings Saved: (%d)", ret);
#endif
  if (ret < 0) {
    return ret;
  }

  get_weather();
  return S_SUCCESS;
}
