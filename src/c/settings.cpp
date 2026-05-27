#include "settings.h"

#include "debug.h"
#include "global.h"

ClaySettings conf;

void ClaySettings::resetToDefaults() {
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
  this->fourData = 1;
  this->fourDataTap = 9;
  this->infoLeftStyle = 1;
  this->infoRightStyle = 1;
  this->infoLeftData = 7;
  this->infoRightData = 8;
  this->infoLeftDataTap = 0;
  this->infoRightDataTap = 0;
  this->bottomStyle = 2;
  this->bottomLeftData = 4;
  this->bottomRightData = 3;
  this->bottomLeftDataTap = 0;
  this->bottomRightDataTap = 0;
  this->weatherProvider = 1;
  this->weatherTempUnit = 1;
  this->weatherUpdateRate = 30;
  this->weatherBoxTop = 0;
  this->weatherBoxBottom = 0;
  this->weatherBoxTopTap = 13;
  this->weatherBoxBottomTap = 25;
  this->weatherDayNight = 15;
  strcpy(this->locationString, "");
  strcpy(this->wuKeyString, "");
  strcpy(this->owmKeyString, "");
  this->batteryStyle = 0;

#if defined(PBL_PLATFORM_APLITE)
  this->enHealth = 0;
  this->infoLeftData = 14;
  this->infoRightData = 14;
#endif

  if (DEBUG) APP_LOG(APP_LOG_LEVEL_DEBUG, "Default settings loaded.");
}

status_t ClaySettings::load() {
  // Load the default settings
  conf.resetToDefaults();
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
    conf.resetToDefaults();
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

  window_stack_pop_all(true);
  window_stack_push(s_main_window, true);

  get_weather();
  return S_SUCCESS;
}
