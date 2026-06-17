#include "settings.h"

#include <string.h>

#include <cstdint>

#include "debug.h"
#include "global.h"
#include "vibes.h"

// This should've been strftime(3) format strings, but Pebble's implementation
// has no way to produce space-padded month number.
static const char kDateFormat[][14] = {
    [0] = "",
    [DateStyle::MonthDay] = "%2d-%2d",
    [DateStyle::MonthPaddedDay] = "%2d-%02d",
    [DateStyle::PaddedMonthDay] = "%02d-%2d",
    [DateStyle::PaddedMonthPaddedDay] = "%02d-%02d",
    [DateStyle::DayMonth] = "%2d-%2d",
    [DateStyle::DayPaddedMonth] = "%2d-%02d",
    [DateStyle::PaddedDayMonth] = "%02d-%2d",
    [DateStyle::PaddedDayPaddedMonth] = "%02d-%02d",
};
static const size_t kNumDateFormats =
    sizeof(kDateFormat) / sizeof(kDateFormat[0]);

static const char kShortDateFormat[kNumDateFormats][13] = {
    [0] = "",
    [DateStyle::MonthDay] = "%2d%2d",
    [DateStyle::MonthPaddedDay] = "%2d%02d",
    [DateStyle::PaddedMonthDay] = "%02d%2d",
    [DateStyle::PaddedMonthPaddedDay] = "%02d%02d",
    [DateStyle::DayMonth] = "%2d%2d",
    [DateStyle::DayPaddedMonth] = "%2d%02d",
    [DateStyle::PaddedDayMonth] = "%02d%2d",
    [DateStyle::PaddedDayPaddedMonth] = "%02d%02d",
};
static const char kDayFormat[kNumDateFormats][5] = {
    [0] = "",
    [DateStyle::MonthDay] = "%2d",
    [DateStyle::MonthPaddedDay] = "%02d",
    [DateStyle::PaddedMonthDay] = "%2d",
    [DateStyle::PaddedMonthPaddedDay] = "%02d",
    [DateStyle::DayMonth] = "%2d",
    [DateStyle::DayPaddedMonth] = "%2d",
    [DateStyle::PaddedDayMonth] = "%02d",
    [DateStyle::PaddedDayPaddedMonth] = "%02d",
};
static const char kMonthFormat[kNumDateFormats][5] = {
    [0] = "",
    [DateStyle::MonthDay] = "%2d",
    [DateStyle::MonthPaddedDay] = "%2d",
    [DateStyle::PaddedMonthDay] = "%02d",
    [DateStyle::PaddedMonthPaddedDay] = "%02d",
    [DateStyle::DayMonth] = "%2d",
    [DateStyle::DayPaddedMonth] = "%02d",
    [DateStyle::PaddedDayMonth] = "%2d",
    [DateStyle::PaddedDayPaddedMonth] = "%02d",
};

uint32_t ClaySettings::MessageKey::Color::Background;
uint32_t ClaySettings::MessageKey::Color::BackgroundText;
uint32_t ClaySettings::MessageKey::Color::Display;
uint32_t ClaySettings::MessageKey::Color::DisplayText;
uint32_t ClaySettings::MessageKey::Color::DisplayBorder;

uint32_t ClaySettings::MessageKey::Weather::Enabled;
uint32_t ClaySettings::MessageKey::Weather::Provider;
uint32_t ClaySettings::MessageKey::Weather::TempUnit;
uint32_t ClaySettings::MessageKey::Weather::UpdateRate;
uint32_t ClaySettings::MessageKey::Weather::DayNight;
ClaySettings::MessageKey::SlotConfig ClaySettings::MessageKey::Weather::TopSlot;
ClaySettings::MessageKey::SlotConfig
    ClaySettings::MessageKey::Weather::BottomSlot;

uint32_t ClaySettings::MessageKey::Vibe::OnBTDisconnect;
uint32_t ClaySettings::MessageKey::Vibe::OnBTConnect;
uint32_t ClaySettings::MessageKey::Vibe::OnHourChange;
uint32_t ClaySettings::MessageKey::Vibe::Strength;

uint32_t ClaySettings::MessageKey::Health::Enabled;

uint32_t ClaySettings::MessageKey::TapDuration;
uint32_t ClaySettings::MessageKey::ShowZero;
uint32_t ClaySettings::MessageKey::MainTimeStyle;
uint32_t ClaySettings::MessageKey::DateStyle;
ClaySettings::MessageKey::SlotConfig ClaySettings::MessageKey::FourCharSlot;
uint32_t ClaySettings::MessageKey::CapitalizeFourCharSlot;

ClaySettings::MessageKey::SlotConfig ClaySettings::MessageKey::InfoLeftSlot;
ClaySettings::MessageKey::SlotConfig ClaySettings::MessageKey::InfoRightSlot;
ClaySettings::MessageKey::SlotConfig ClaySettings::MessageKey::BottomLeftSlot;
ClaySettings::MessageKey::SlotConfig ClaySettings::MessageKey::BottomRightSlot;
uint32_t ClaySettings::MessageKey::InfoLeftStyle;
uint32_t ClaySettings::MessageKey::InfoRightStyle;
uint32_t ClaySettings::MessageKey::BottomSlotsStyle;

uint32_t ClaySettings::MessageKey::BrandingLogo;
uint32_t ClaySettings::MessageKey::BrandingTop;
uint32_t ClaySettings::MessageKey::BrandingBottom;
uint32_t ClaySettings::MessageKey::ToggleBold;
uint32_t ClaySettings::MessageKey::BrandingLabel;
uint32_t ClaySettings::MessageKey::BrandingStyle;
uint32_t ClaySettings::MessageKey::BatteryStyle;

Settings::Settings() : conf_(conf) { InitMessageKeys(); }

void Settings::InitMessageKeys() {
  if (ClaySettings::MessageKey::Color::Background != 0) return;
  ClaySettings::MessageKey::Color::Background = MESSAGE_KEY_Color;
  ClaySettings::MessageKey::Color::BackgroundText = MESSAGE_KEY_Color + 1;
  ClaySettings::MessageKey::Color::Display = MESSAGE_KEY_Color + 2;
  ClaySettings::MessageKey::Color::DisplayText = MESSAGE_KEY_Color + 3;
  ClaySettings::MessageKey::Color::DisplayBorder = MESSAGE_KEY_Color + 4;

  ClaySettings::MessageKey::Weather::Enabled = MESSAGE_KEY_enWeather;
  ClaySettings::MessageKey::Weather::Provider = MESSAGE_KEY_wConf;
  ClaySettings::MessageKey::Weather::TempUnit = MESSAGE_KEY_wConf + 1;
  ClaySettings::MessageKey::Weather::UpdateRate = MESSAGE_KEY_wConf + 3;
  ClaySettings::MessageKey::Weather::DayNight = MESSAGE_KEY_wConf + 4;

  ClaySettings::MessageKey::Weather::TopSlot = {
      .DataSource = MESSAGE_KEY_wConf + 6,
      .TapDataSource = MESSAGE_KEY_wConf + 8,
  };

  ClaySettings::MessageKey::Weather::BottomSlot = {
      .DataSource = MESSAGE_KEY_wConf + 7,
      .TapDataSource = MESSAGE_KEY_wConf + 9,
  };

  ClaySettings::MessageKey::Vibe::OnBTDisconnect = MESSAGE_KEY_VibeConf;
  ClaySettings::MessageKey::Vibe::OnBTConnect = MESSAGE_KEY_VibeConf + 1;
  ClaySettings::MessageKey::Vibe::OnHourChange = MESSAGE_KEY_VibeConf + 2;
  ClaySettings::MessageKey::Vibe::Strength = MESSAGE_KEY_VibeConf + 3;

  ClaySettings::MessageKey::Health::Enabled = MESSAGE_KEY_enHealth;

  ClaySettings::MessageKey::TapDuration = MESSAGE_KEY_TapDuration;
  ClaySettings::MessageKey::ShowZero = MESSAGE_KEY_showZero;
  ClaySettings::MessageKey::MainTimeStyle = MESSAGE_KEY_mainTimeStyle;
  ClaySettings::MessageKey::DateStyle = MESSAGE_KEY_dateStyle;
  ClaySettings::MessageKey::FourCharSlot = {
      .DataSource = MESSAGE_KEY_FourConf + 1,
      .TapDataSource = MESSAGE_KEY_FourConf + 2,
  };
  ClaySettings::MessageKey::CapitalizeFourCharSlot = MESSAGE_KEY_FourConf;

  ClaySettings::MessageKey::InfoLeftSlot = {
      .DataSource = MESSAGE_KEY_InfoBarConf + 1,
      .TapDataSource = MESSAGE_KEY_InfoBarConf + 2,
  };
  ClaySettings::MessageKey::InfoRightSlot = {
      .DataSource = MESSAGE_KEY_InfoBarConf + 4,
      .TapDataSource = MESSAGE_KEY_InfoBarConf + 5,
  };
  ClaySettings::MessageKey::BottomLeftSlot = {
      .DataSource = MESSAGE_KEY_BottomBarConf + 1,
      .TapDataSource = MESSAGE_KEY_BottomBarConf + 2,
  };
  ClaySettings::MessageKey::BottomRightSlot = {
      .DataSource = MESSAGE_KEY_BottomBarConf + 3,
      .TapDataSource = MESSAGE_KEY_BottomBarConf + 4,
  };
  ClaySettings::MessageKey::InfoLeftStyle = MESSAGE_KEY_InfoBarConf;
  ClaySettings::MessageKey::InfoRightStyle = MESSAGE_KEY_InfoBarConf + 3;
  ClaySettings::MessageKey::BottomSlotsStyle = MESSAGE_KEY_BottomBarConf;

  ClaySettings::MessageKey::BrandingLogo = MESSAGE_KEY_bConf;
  ClaySettings::MessageKey::BrandingTop = MESSAGE_KEY_bConf + 1;
  ClaySettings::MessageKey::BrandingBottom = MESSAGE_KEY_bConf + 2;
  ClaySettings::MessageKey::ToggleBold = MESSAGE_KEY_bConf + 3;
  ClaySettings::MessageKey::BrandingLabel = MESSAGE_KEY_bConf + 4;
  ClaySettings::MessageKey::BrandingStyle = MESSAGE_KEY_bConf + 5;
  ClaySettings::MessageKey::BatteryStyle = MESSAGE_KEY_bConf + 6;
}

ClaySettings conf;

void ClaySettings::reset() {
  version = VERSION;

  bgColor = GColorBlack;
  displayColor = GColorWhite;
  displayTextColor = GColorBlack;
  displayBorderColor = GColorBlack;
  bgTextColor = GColorWhite;
  bgBrandColor = GColorWhite;

  btDCVibe = Vibes::None;
  btConVibe = Vibes::None;
  hourVibe = Vibes::None;
  vibeStrength = 3;
  enHealth = true;
  enWeather = true;
  tapDuration = 3;
  showZero = true;
  mainTimeStyle = 2;
  dateStyle = DateStyle::MonthPaddedDay;
  brandingStyle = 1;
  brandingLogo = 1;
  brandingTop = 1;
  brandingBottom = 2;
  toggleBold = 1;
  brandingLabel = 1;
  fourCaps = 1;
  fourData = RegularDataSource::DayOfWeek;
  fourDataTap = RegularDataSource::WeatherCurrentTemperature;
  infoLeftStyle = InfoSlotConfig::StyleSmaller;
  infoRightStyle = InfoSlotConfig::StyleSmaller;
  infoLeftData = RegularDataSource::Steps;
  infoRightData = RegularDataSource::Heartrate;
  infoLeftDataTap = RegularDataSource::Disabled;
  infoRightDataTap = RegularDataSource::Disabled;
  bottomStyle = InfoSlotConfig::StyleLarger;
  bottomLeftData = RegularDataSource::Year;
  bottomRightData = RegularDataSource::Date;
  bottomLeftDataTap = RegularDataSource::Disabled;
  bottomRightDataTap = RegularDataSource::Disabled;
  weatherProvider = 1;
  weatherTempUnit = 1;
  weatherUpdateRate = 30;
  weatherBoxTop = WeatherDataSource::Disabled;
  weatherBoxBottom = WeatherDataSource::Disabled;
  weatherBoxTopTap = WeatherDataSource::LocationAndCurrentWeather;
  weatherBoxBottomTap = WeatherDataSource::TempsAndSunriseSunsetTimes;
  weatherDayNight = 15;
  memset(locationString, 0, sizeof(locationString));
  memset(wuKeyString, 0, sizeof(wuKeyString));
  memset(owmKeyString, 0, sizeof(owmKeyString));
  batteryStyle = 0;

#if !defined(PBL_HEALTH)
  enHealth = false;
  infoLeftData = RegularDataSource::CurrentConditions;
  infoRightData = RegularDataSource::CurrentConditions;
#endif

  DEBUG_LOG("Default settings loaded.");
}

status_t ClaySettings::load() {
  // Load the default settings
  conf.reset();
  // Read settings from persistent storage, if they exist
  int ret = persist_read_data(SETTINGS_KEY, &conf, sizeof(conf));
  DEBUG_LOG("Config: Persistent Settings Loaded (%d)", ret);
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
  DEBUG_LOG("Config: Persistent Settings Saved: (%d)", ret);
  if (ret < 0) {
    return ret;
  }

  return S_SUCCESS;
}

char ClaySettings::TemperatureUnit() const {
  switch (weatherTempUnit) {
    case 1:
      return 'C';
    case 2:
      return 'F';
  }
  return 'K';
}

uint32_t Settings::WeatherUpdateInterval() const {
  if (conf_.weatherUpdateRate < 15) {
    // Hours
    return conf.weatherUpdateRate * 3600;
  }
  // Otherwise, minutes.
  return conf.weatherUpdateRate * 60;
}

DataSource regularDataSource(RegularDataSource v) {
  switch (v) {
    case RegularDataSource::Disabled:
      return DataSource::Disabled;
    case RegularDataSource::DayOfWeek:
      return DataSource::DayOfWeek;
    case RegularDataSource::MonthName:
      return DataSource::MonthName;
    case RegularDataSource::Date:
      return DataSource::Date;
    case RegularDataSource::Year:
      return DataSource::Year;
    case RegularDataSource::BatteryLevel:
      return DataSource::BatteryLevel;
    case RegularDataSource::BatteryLevelNoPercentSign:
      return DataSource::BatteryLevelNoPercentSign;
    case RegularDataSource::Steps:
      return DataSource::Steps;
    case RegularDataSource::Heartrate:
      return DataSource::Heartrate;
    case RegularDataSource::WeatherCurrentTemperature:
      return DataSource::WeatherCurrentTemperature;
    case RegularDataSource::SunriseTime:
      return DataSource::SunriseTime;
    case RegularDataSource::SunsetTime:
      return DataSource::SunsetTime;
    case RegularDataSource::CurrentConditions:
      return DataSource::CurrentWeather;
    case RegularDataSource::ForecastConditions:
      return DataSource::ForecastWeather;
    case RegularDataSource::DayOfMonth:
      return DataSource::DayOfMonth;
    case RegularDataSource::WeekNumber:
      return DataSource::WeekNumber;
    case RegularDataSource::MonthNumber:
      return DataSource::MonthNumber;
    case RegularDataSource::Blank:
      return DataSource::Blank;
  }
  // unreachable
  return DataSource::Disabled;
}

DataSource weatherDataSource(WeatherDataSource v) {
  switch (v) {
    case WeatherDataSource::Disabled:
      return DataSource::Disabled;
    case WeatherDataSource::Location:
      return DataSource::Location;
    case WeatherDataSource::Temperatures:
      return DataSource::Temperatures;
    case WeatherDataSource::CurrentWeather:
      return DataSource::CurrentWeather;
    case WeatherDataSource::ForecastWeather:
      return DataSource::ForecastWeather;
    case WeatherDataSource::SunriseSunsetTimes:
      return DataSource::SunriseSunsetTimes;
    case WeatherDataSource::LocationAndTemps:
      return DataSource::LocationAndTemps;
    case WeatherDataSource::LocationAndCurrentWeather:
      return DataSource::LocationAndCurrentWeather;
    case WeatherDataSource::LocationAndForecastWeather:
      return DataSource::LocationAndForecastWeather;
    case WeatherDataSource::LocationAndSunriseSunsetTimes:
      return DataSource::LocationAndSunriseSunsetTimes;
    case WeatherDataSource::TempsAndLocation:
      return DataSource::TempsAndLocation;
    case WeatherDataSource::TempsAndCurrentWeather:
      return DataSource::TempsAndCurrentWeather;
    case WeatherDataSource::TempsAndForecastWeather:
      return DataSource::TempsAndForecastWeather;
    case WeatherDataSource::TempsAndSunriseSunsetTimes:
      return DataSource::TempsAndSunriseSunsetTimes;
    case WeatherDataSource::CurrentWeatherAndForecastWeather:
      return DataSource::CurrentWeatherAndForecastWeather;
    case WeatherDataSource::ForecastWeatherAndCurrentWeather:
      return DataSource::ForecastWeatherAndCurrentWeather;
    case WeatherDataSource::Blank:
      return DataSource::Blank;
  }
  // unreachable
  return DataSource::Disabled;
}

DateStyle::Value ClaySettings::DateStyleIfNeeded(DataSource a,
                                                 DataSource b) const {
  for (auto s : {a, b}) {
    switch (s) {
      case DataSource::Date:
      case DataSource::DayOfMonth:
      case DataSource::MonthNumber:
        return dateStyle.value;
      default:
        break;
    }
  }
  return DateStyle::Value(0);
}

InfoSlotConfig ClaySettings::SlotConfig(InfoSlot slot) const {
  switch (slot) {
    case InfoSlot::TopBranding: {
      const auto normal = weatherDataSource(weatherBoxTop);
      const auto tap = weatherDataSource(weatherBoxTopTap);
      const auto ds = DateStyleIfNeeded(normal, tap);
      return {normal, tap, false, InfoSlotConfig::StyleSmaller, ds};
    }
    case InfoSlot::BottomBranding: {
      const auto normal = weatherDataSource(weatherBoxBottom);
      const auto tap = weatherDataSource(weatherBoxBottomTap);
      const auto ds = DateStyleIfNeeded(normal, tap);
      return {normal, tap, false, InfoSlotConfig::StyleSmaller, ds};
    }
    case InfoSlot::TopLeft: {
      const auto normal = regularDataSource(infoLeftData);
      const auto tap = regularDataSource(infoLeftDataTap);
      const auto ds = DateStyleIfNeeded(normal, tap);
      return {normal, tap, true, infoLeftStyle, ds};
    }
    case InfoSlot::TopRight: {
      const auto normal = regularDataSource(infoRightData);
      const auto tap = regularDataSource(infoRightDataTap);
      const auto ds = DateStyleIfNeeded(normal, tap);
      return {normal, tap, true, infoRightStyle, ds};
    }
    case InfoSlot::BottomLeft: {
      const auto normal = regularDataSource(bottomLeftData);
      const auto tap = regularDataSource(bottomLeftDataTap);
      const auto ds = DateStyleIfNeeded(normal, tap);
      return {normal, tap, true, bottomStyle, ds};
    }
    case InfoSlot::BottomRight: {
      const auto normal = regularDataSource(bottomRightData);
      const auto tap = regularDataSource(bottomRightDataTap);
      const auto ds = DateStyleIfNeeded(normal, tap);
      return {normal, tap, true, bottomStyle, ds};
    }
    case InfoSlot::FourChar: {
      const auto normal = regularDataSource(fourData);
      const auto tap = regularDataSource(fourDataTap);
      const auto ds = DateStyleIfNeeded(normal, tap);
      return {normal, tap, fourCaps, InfoSlotConfig::StyleLarger, ds};
    }
    case InfoSlot::BottomJoined: {
      InfoSlotConfig r = {DataSource::Disabled, DataSource::Disabled, true,
                          bottomStyle, DateStyle::Value(0)};
      if (bottomLeftData == bottomRightData &&
          (bottomLeftData == RegularDataSource::CurrentConditions ||
           bottomLeftData == RegularDataSource::ForecastConditions)) {
        r.Normal = regularDataSource(bottomLeftData);
      }
      if (bottomLeftDataTap == bottomRightDataTap &&
          (bottomLeftDataTap == RegularDataSource::CurrentConditions ||
           bottomLeftDataTap == RegularDataSource::ForecastConditions)) {
        r.Tap = regularDataSource(bottomLeftDataTap);
      }
      r.GlobalDateStyle = DateStyleIfNeeded(r.Normal, r.Tap);
      return r;
    }
  }
  // unreachable
  return {};
}

bool ClaySettings::ProcessMessage(Dict* dict) {
  APP_LOG(APP_LOG_LEVEL_INFO, "Received Config data.");

  for (const auto& kv : *dict) {
    if (kv.Key() == MessageKey::Color::Background) {
      if (auto v = kv.IntValue()) {
        bgColor = GColorFromHEX(v.value());
      }
    } else if (kv.Key() == MessageKey::Color::BackgroundText) {
      if (auto v = kv.IntValue()) {
        bgTextColor = GColorFromHEX(v.value());
        bgBrandColor = bgTextColor;
      }
    } else if (kv.Key() == MessageKey::Color::Display) {
      if (auto v = kv.IntValue()) {
        displayColor = GColorFromHEX(v.value());
      }
    } else if (kv.Key() == MessageKey::Color::DisplayText) {
      if (auto v = kv.IntValue()) {
        displayTextColor = GColorFromHEX(v.value());
      }
    } else if (kv.Key() == MessageKey::Color::DisplayBorder) {
      if (auto v = kv.IntValue()) {
        displayBorderColor = GColorFromHEX(v.value());
      }
    } else if (kv.Key() == MessageKey::Weather::Provider) {
      if (auto v = kv.ToUint()) {
        weatherProvider = v.value();
      }
    } else if (kv.Key() == MessageKey::Weather::TempUnit) {
      if (auto v = kv.ToUint()) {
        weatherTempUnit = v.value();
      }
    } else if (kv.Key() == MessageKey::Weather::UpdateRate) {
      if (auto v = kv.ToUint()) {
        weatherUpdateRate = v.value();
      }
    } else if (kv.Key() == MessageKey::Weather::DayNight) {
      if (auto v = kv.ToUint()) {
        weatherDayNight = v.value();
      }
    } else if (kv.Key() == MessageKey::Weather::TopSlot.DataSource) {
      if (auto v = kv.ToUint()) {
        weatherBoxTop = WeatherDataSource{v.value()};
      }
    } else if (kv.Key() == MessageKey::Weather::BottomSlot.DataSource) {
      if (auto v = kv.ToUint()) {
        weatherBoxBottom = WeatherDataSource{v.value()};
      }
    } else if (kv.Key() == MessageKey::Weather::TopSlot.TapDataSource) {
      if (auto v = kv.ToUint()) {
        weatherBoxTopTap = WeatherDataSource{v.value()};
      }
    } else if (kv.Key() == MessageKey::Weather::BottomSlot.TapDataSource) {
      if (auto v = kv.ToUint()) {
        weatherBoxBottomTap = WeatherDataSource{v.value()};
      }
    } else if (kv.Key() == MessageKey::Vibe::OnBTDisconnect) {
      if (auto v = kv.ToUint()) {
        btDCVibe = Vibes::Pattern(v.value());
      }
    } else if (kv.Key() == MessageKey::Vibe::OnBTConnect) {
      if (auto v = kv.ToUint()) {
        btConVibe = Vibes::Pattern(v.value());
      }
    } else if (kv.Key() == MessageKey::Vibe::OnHourChange) {
      if (auto v = kv.ToUint()) {
        hourVibe = Vibes::Pattern(v.value());
      }
    } else if (kv.Key() == MessageKey::Vibe::Strength) {
      if (auto v = kv.IntValue()) {
        vibeStrength = v.value();
      }
    } else if (kv.Key() == MessageKey::Health::Enabled) {
      if (auto v = kv.IntValue()) {
        enHealth = v.value() == 1;
      }
    } else if (kv.Key() == MessageKey::Weather::Enabled) {
      if (auto v = kv.IntValue()) {
        enWeather = v.value() == 1;
      }
    } else if (kv.Key() == MessageKey::TapDuration) {
      if (auto v = kv.IntValue()) {
        tapDuration = v.value();
      }
    } else if (kv.Key() == MessageKey::ShowZero) {
      if (auto v = kv.IntValue()) {
        showZero = v.value() == 1;
      }
    } else if (kv.Key() == MessageKey::MainTimeStyle) {
      if (auto v = kv.ToUint()) {
        mainTimeStyle = v.value();
      }
    } else if (kv.Key() == MessageKey::DateStyle) {
      if (auto v = kv.ToUint()) {
        dateStyle = DateStyle::Value(v.value());
      }
    } else if (kv.Key() == MessageKey::FourCharSlot.DataSource) {
      if (auto v = kv.ToUint()) {
        fourData = RegularDataSource{v.value()};
      }
    } else if (kv.Key() == MessageKey::FourCharSlot.TapDataSource) {
      if (auto v = kv.ToUint()) {
        fourDataTap = RegularDataSource{v.value()};
      }
    } else if (kv.Key() == MessageKey::CapitalizeFourCharSlot) {
      if (auto v = kv.IntValue()) {
        fourCaps = v.value() == 1;
      }
    } else if (kv.Key() == MessageKey::InfoLeftStyle) {
      if (auto v = kv.ToUint()) {
        infoLeftStyle = InfoSlotConfig::StyleType(v.value());
      }
    } else if (kv.Key() == MessageKey::InfoLeftSlot.DataSource) {
      if (auto v = kv.ToUint()) {
        infoLeftData = RegularDataSource{v.value()};
      }
    } else if (kv.Key() == MessageKey::InfoLeftSlot.TapDataSource) {
      if (auto v = kv.ToUint()) {
        infoLeftDataTap = RegularDataSource{v.value()};
      }
    } else if (kv.Key() == MessageKey::InfoRightStyle) {
      if (auto v = kv.ToUint()) {
        infoRightStyle = InfoSlotConfig::StyleType(v.value());
      }
    } else if (kv.Key() == MessageKey::InfoRightSlot.DataSource) {
      if (auto v = kv.ToUint()) {
        infoRightData = RegularDataSource{v.value()};
      }
    } else if (kv.Key() == MessageKey::InfoRightSlot.TapDataSource) {
      if (auto v = kv.ToUint()) {
        infoRightDataTap = RegularDataSource{v.value()};
      }
    } else if (kv.Key() == MessageKey::BottomSlotsStyle) {
      if (auto v = kv.ToUint()) {
        bottomStyle = InfoSlotConfig::StyleType(v.value());
      }
    } else if (kv.Key() == MessageKey::BottomLeftSlot.DataSource) {
      if (auto v = kv.ToUint()) {
        bottomLeftData = RegularDataSource{v.value()};
      }
    } else if (kv.Key() == MessageKey::BottomLeftSlot.TapDataSource) {
      if (auto v = kv.ToUint()) {
        bottomLeftDataTap = RegularDataSource{v.value()};
      }
    } else if (kv.Key() == MessageKey::BottomRightSlot.DataSource) {
      if (auto v = kv.ToUint()) {
        bottomRightData = RegularDataSource{v.value()};
      }
    } else if (kv.Key() == MessageKey::BottomRightSlot.TapDataSource) {
      if (auto v = kv.ToUint()) {
        bottomRightDataTap = RegularDataSource{v.value()};
      }
    } else if (kv.Key() == MessageKey::BrandingLogo) {
      if (auto v = kv.ToUint()) {
        brandingLogo = v.value();
      }
    } else if (kv.Key() == MessageKey::BrandingTop) {
      if (auto v = kv.ToUint()) {
        brandingTop = v.value();
      }
    } else if (kv.Key() == MessageKey::BrandingBottom) {
      if (auto v = kv.ToUint()) {
        brandingBottom = v.value();
      }
    } else if (kv.Key() == MessageKey::ToggleBold) {
      if (auto v = kv.IntValue()) {
        toggleBold = v.value() == 1;
      }
    } else if (kv.Key() == MessageKey::BrandingLabel) {
      if (auto v = kv.IntValue()) {
        brandingLabel = v.value() == 1;
      }
    } else if (kv.Key() == MessageKey::BrandingStyle) {
      if (auto v = kv.ToUint()) {
        brandingStyle = v.value();
      }
    } else if (kv.Key() == MessageKey::BatteryStyle) {
      if (auto v = kv.ToUint()) {
        batteryStyle = v.value();
      }
    }
  }

  save();

  return true;
}

void Settings::Subscribe(Subscriber* sub) { subscribers_.push_back(sub); }

void Settings::Unsubscribe(Subscriber* sub) { subscribers_.del(sub); }

void Settings::NotifySubscribers() {
  for (const auto& sub : subscribers_) {
    sub->SettingsChanged();
  }
}

void DateStyle::FormatDate(BufferView& buf, struct tm* ts, bool shorter) const {
  if (value > 0 && value < kNumDateFormats) {
    const char* fmt = kDateFormat[value];
    if (shorter) fmt = kShortDateFormat[value];
    switch (value) {
      case MonthDay:
      case MonthPaddedDay:
      case PaddedMonthDay:
      case PaddedMonthPaddedDay:
        snprintf(buf.data(), buf.capacity(), fmt, ts->tm_mon + 1, ts->tm_mday);
        break;
      case DayMonth:
      case DayPaddedMonth:
      case PaddedDayMonth:
      case PaddedDayPaddedMonth:
        snprintf(buf.data(), buf.capacity(), fmt, ts->tm_mday, ts->tm_mon + 1);
        break;
    }
  }
}

void DateStyle::FormatDay(BufferView& buf, struct tm* ts) const {
  if (value > 0 && value < kNumDateFormats) {
    const char* fmt = kDayFormat[value];
    snprintf(buf.data(), buf.capacity(), fmt, ts->tm_mday);
  }
}

void DateStyle::FormatMonth(BufferView& buf, struct tm* ts) const {
  if (value > 0 && value < kNumDateFormats) {
    const char* fmt = kMonthFormat[value];
    snprintf(buf.data(), buf.capacity(), fmt, ts->tm_mon + 1);
  }
}
