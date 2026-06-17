#pragma once

#include <cstdint>

#include "buffer.h"
#include "dict.h"
#include "pebble.h"
#include "vector.h"
#include "vibes.h"

enum class InfoSlot : uint8_t {
  TopBranding,
  BottomBranding,

  TopLeft,
  TopRight,
  BottomLeft,
  BottomRight,
  BottomJoined,
  FourChar,  // above TopLeft, left of battery/BT indicators
};

enum class RegularDataSource : unsigned char {
  Disabled = 0,
  DayOfWeek = 1,
  MonthName = 2,
  Date = 3,
  Year = 4,
  BatteryLevel = 5,
  BatteryLevelNoPercentSign = 6,
  Steps = 7,
  Heartrate = 8,
  WeatherCurrentTemperature = 9,
  SunriseTime = 12,
  SunsetTime = 13,
  CurrentConditions = 14,
  ForecastConditions = 15,
  DayOfMonth = 16,
  WeekNumber = 17,
  MonthNumber = 18,

  Blank = 255,
};

enum class WeatherDataSource : unsigned char {
  Disabled = 0,
  Location = 1,
  Temperatures = 2,
  CurrentWeather = 3,
  ForecastWeather = 4,
  SunriseSunsetTimes = 5,

  LocationAndTemps = 12,
  LocationAndCurrentWeather = 13,
  LocationAndForecastWeather = 14,
  LocationAndSunriseSunsetTimes = 15,

  TempsAndLocation = 21,
  TempsAndCurrentWeather = 23,
  TempsAndForecastWeather = 24,
  TempsAndSunriseSunsetTimes = 25,

  CurrentWeatherAndForecastWeather = 34,
  ForecastWeatherAndCurrentWeather = 43,

  Blank = 255,
};

enum class DataSource : unsigned char {
  // Short slots
  Disabled,
  DayOfWeek,
  MonthName,
  Date,
  Year,
  BatteryLevel,
  BatteryLevelNoPercentSign,
  Steps,
  Heartrate,
  WeatherCurrentTemperature,
  SunriseTime,
  SunsetTime,
  DayOfMonth,
  WeekNumber,
  MonthNumber,

  // Longer values, for top&bottom branding slots
  Location,
  Temperatures,
  CurrentWeather,
  ForecastWeather,
  SunriseSunsetTimes,

  LocationAndTemps,
  LocationAndCurrentWeather,
  LocationAndForecastWeather,
  LocationAndSunriseSunsetTimes,

  TempsAndLocation,
  TempsAndCurrentWeather,
  TempsAndForecastWeather,
  TempsAndSunriseSunsetTimes,

  CurrentWeatherAndForecastWeather,
  ForecastWeatherAndCurrentWeather,

  Blank = 255,
};

struct DateStyle {
  enum Value : unsigned char {
    MonthDay = 1,
    MonthPaddedDay = 2,
    PaddedMonthDay = 3,
    PaddedMonthPaddedDay = 4,
    DayMonth = 5,
    DayPaddedMonth = 6,
    PaddedDayMonth = 7,
    PaddedDayPaddedMonth = 8,
  };

  DateStyle() : value(Value(0)) {}
  DateStyle(Value v) : value(v) {}
  void FormatDate(BufferView &buf, struct tm *ts, bool shorter) const;
  void FormatDay(BufferView &buf, struct tm *ts) const;
  void FormatMonth(BufferView &buf, struct tm *ts) const;

  Value value;
};

struct InfoSlotConfig {
  enum StyleType : unsigned char {
    StyleHidden = 0,
    StyleSmaller = 1,
    StyleLarger = 2
  };

  DataSource Normal;
  DataSource Tap;
  bool UpperCase;
  StyleType Style;

  // not used directly, but present to detect when it changes
  DateStyle::Value GlobalDateStyle;

  bool operator==(const InfoSlotConfig &other) const {
    return Normal == other.Normal && Tap == other.Tap &&
           UpperCase == other.UpperCase && Style == other.Style &&
           GlobalDateStyle == other.GlobalDateStyle;
  }
  bool operator!=(const InfoSlotConfig &other) const {
    return !operator==(other);
  }
};

struct ClaySettings {
 private:
  void reset();

 public:
  status_t load();
  status_t save();
  bool ProcessMessage(Dict *dict);
  InfoSlotConfig SlotConfig(InfoSlot) const;
  char TemperatureUnit() const;

 private:
  DateStyle::Value DateStyleIfNeeded(DataSource a, DataSource b) const;

 public:
  struct MessageKey {
    struct Color {
      static uint32_t Background;
      static uint32_t BackgroundText;
      static uint32_t Display;
      static uint32_t DisplayText;
      static uint32_t DisplayBorder;
    };
    struct SlotConfig {
      uint32_t DataSource;
      uint32_t TapDataSource;
    };
    struct Weather {
      static uint32_t Enabled;
      static uint32_t Provider;
      static uint32_t TempUnit;
      static uint32_t UpdateRate;
      static uint32_t DayNight;
      static SlotConfig TopSlot;
      static SlotConfig BottomSlot;
    };
    struct Vibe {
      static uint32_t Strength;
      static uint32_t OnBTDisconnect;
      static uint32_t OnBTConnect;
      static uint32_t OnHourChange;
    };
    struct Health {
      static uint32_t Enabled;
    };
    static uint32_t TapDuration;
    static uint32_t ShowZero;
    static uint32_t MainTimeStyle;
    static uint32_t DateStyle;
    static SlotConfig FourCharSlot;
    static uint32_t CapitalizeFourCharSlot;
    static SlotConfig InfoLeftSlot;
    static SlotConfig InfoRightSlot;
    static uint32_t InfoLeftStyle;
    static uint32_t InfoRightStyle;
    static SlotConfig BottomLeftSlot;
    static SlotConfig BottomRightSlot;
    static uint32_t BottomSlotsStyle;
    static uint32_t BrandingLogo;
    static uint32_t BrandingTop;
    static uint32_t BrandingBottom;
    static uint32_t ToggleBold;
    static uint32_t BrandingLabel;
    static uint32_t BrandingStyle;
    static uint32_t BatteryStyle;
  };

  unsigned int version;
  bool showZero;
  bool enHealth;
  bool enWeather;
  unsigned char tapDuration;

  Vibes::Pattern btDCVibe;
  Vibes::Pattern btConVibe;
  Vibes::Pattern hourVibe;
  unsigned char vibeStrength;

  unsigned char mainTimeStyle;
  DateStyle dateStyle;

  InfoSlotConfig::StyleType infoLeftStyle;
  InfoSlotConfig::StyleType infoRightStyle;
  RegularDataSource infoLeftData;
  RegularDataSource infoRightData;
  RegularDataSource infoLeftDataTap;
  RegularDataSource infoRightDataTap;

  InfoSlotConfig::StyleType bottomStyle;
  RegularDataSource bottomLeftData;
  RegularDataSource bottomRightData;
  RegularDataSource bottomLeftDataTap;
  RegularDataSource bottomRightDataTap;

  unsigned char brandingStyle;
  unsigned char brandingLogo;
  unsigned char brandingTop;
  unsigned char brandingBottom;
  unsigned char brandingLabel;
  bool toggleBold;

  RegularDataSource fourData;
  RegularDataSource fourDataTap;
  unsigned char fourCaps;
  unsigned char toggleLabelStyle;
  unsigned char batteryStyle;

  WeatherDataSource weatherBoxTop;
  WeatherDataSource weatherBoxBottom;
  WeatherDataSource weatherBoxTopTap;
  WeatherDataSource weatherBoxBottomTap;
  unsigned char weatherProvider;
  unsigned char weatherTempUnit;
  unsigned char weatherUpdateRate;
  unsigned char weatherDayNight;

  char locationString[32];
  char wuKeyString[32];
  char owmKeyString[32];

  GColor bgColor;
  GColor bgTextColor;
  GColor bgBrandColor;
  GColor displayColor;
  GColor displayTextColor;
  GColor displayBorderColor;
};

extern ClaySettings conf;

class Settings {
 public:
  Settings();
  const ClaySettings &data() const { return conf; }
  status_t load() { return conf.load(); }
  status_t save() { return conf.save(); }
  bool ProcessMessage(Dict *dict) {
    auto r = conf.ProcessMessage(dict);
    NotifySubscribers();
    return r;
  }
  InfoSlotConfig SlotConfig(InfoSlot slot) const {
    return conf.SlotConfig(slot);
  }
  char TemperatureUnit() const { return conf.TemperatureUnit(); }
  uint32_t WeatherUpdateInterval() const;

  class Subscriber {
   public:
    virtual void SettingsChanged() = 0;
  };

  void Subscribe(Subscriber *);
  void Unsubscribe(Subscriber *);

 private:
  static void InitMessageKeys();
  void NotifySubscribers();

  Vector<Subscriber *> subscribers_;
  ClaySettings &conf_;
};
