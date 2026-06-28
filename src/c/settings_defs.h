#pragma once

#include "buffer.h"
#include "layout.h"
#include "pebble.h"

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

  Fill = 254,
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

  Fill = 254,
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

  Fill = 254,
  Blank = 255,
};

struct MainTimeStyle {
  enum Value : unsigned char {
    Smaller = 1,
    Larger = 2,
    SmallerWithSeconds = 3,
  };

  MainTimeStyle() : value(Value(0)) {}
  MainTimeStyle(Value v) : value(v) {}
  MainTimeStyle(int v) : value((Value)v) {}
  operator Value() const { return value; }

  bool WantSeconds() const { return value == SmallerWithSeconds; }

  Value value;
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
  enum StyleValue : unsigned char {
    StyleHidden = 0,
    StyleSmaller = 1,
    StyleLarger = 2
  };
  struct StyleType {
    StyleType() : value(StyleValue(0)) {}
    StyleType(StyleValue v) : value(v) {}
    StyleType(int v) : value(StyleValue(v)) {}
    operator StyleValue() const { return value; }

    size_t MaxLength(InfoSlot slot) const;

    StyleValue value;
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

struct TopLogo {
  enum Value : unsigned char {
    None = 0,
    Pebble = 1,
    PebbleBold = 2,
    Casio = 3,
  };

  TopLogo() : value(None) {}
  TopLogo(Value v) : value(v) {}
  TopLogo(int v) : value(Value(v)) {}
  operator Value() const { return value; }
  operator bitmap::branding::ID() const {
    switch (value) {
      case None:
        return bitmap::branding::ID(0);
      case Pebble:
        return bitmap::branding::Pebble;
      case PebbleBold:
        return bitmap::branding::PebbleBold;
      case Casio:
        return bitmap::branding::Casio;
    }
    return bitmap::branding::ID(0);
  }

  Value value;
};

struct TopSlogan {
  enum Value : unsigned char {
    None = 0,
    SevenDayBattery = 1,
    Smartwatch = 2,
    AlarmChrono = 3,
    NotAniWatch = 4,
    WaterResist = 5,
  };

  TopSlogan() : value(None) {}
  TopSlogan(Value v) : value(v) {}
  TopSlogan(int v) : value(Value(v)) {}
  operator Value() const { return value; }
  operator bitmap::branding::ID() const {
    switch (value) {
      case None:
        return bitmap::branding::ID(0);
      case SevenDayBattery:
        return bitmap::branding::SevenDayBattery;
      case Smartwatch:
        return bitmap::branding::Smartwatch;
      case AlarmChrono:
        return bitmap::branding::AlarmChrono;
      case NotAniWatch:
        return bitmap::branding::NotAniWatch;
      case WaterResist:
        return bitmap::branding::WaterResist;
    }
    return bitmap::branding::ID(0);
  }

  Value value;
};

struct BottomSlogan {
  enum Value : unsigned char {
    None = 0,
    WaterResistBold = 1,
    WaterResist = 2,
    SevenDayBattery = 3,
  };
  BottomSlogan() : value(None) {}
  BottomSlogan(Value v) : value(v) {}
  BottomSlogan(int v) : value(Value(v)) {}
  operator Value() const { return value; }
  operator bitmap::branding::ID() const {
    switch (value) {
      case None:
        return bitmap::branding::ID(0);
      case WaterResistBold:
        return bitmap::branding::BottomWaterResistBold;
      case WaterResist:
        return bitmap::branding::BottomWaterResist;
      case SevenDayBattery:
        return bitmap::branding::BottomSevenDayBattery;
    }
    return bitmap::branding::ID(0);
  }

  Value value;
};

struct DisplayStyle {
  enum Value : unsigned char {
    Clean = 0,
    W800 = 1,
    W96H = 2,
    OnlyBottomDivider = 3,
    OnlyToggleDivider = 4,
    BothDividers = 5,
  };

  DisplayStyle() : value(Value(0)) {}
  DisplayStyle(Value v) : value(v) {}
  DisplayStyle(int v) : value(Value(v)) {}
  operator Value() const { return value; }

  bool WantToggleDivider() const {
    return value == W800 || value == W96H || value == OnlyToggleDivider ||
           value == BothDividers;
  }
  bool WantBottomDivider() const {
    return value == W800 || value == OnlyBottomDivider || value == BothDividers;
  }

  Value value;
};

struct BatteryStyle {
  enum Value : unsigned char {
    ToggleBar = 0,
    FullHeightBar = 1,
    Numbers = 2,
  };
  BatteryStyle() : value(Value(0)) {}
  BatteryStyle(Value v) : value(v) {}
  BatteryStyle(int v) : value(Value(v)) {}
  operator Value() const { return value; }

  Value value;
};
