#pragma once

#include <cstdint>

#include "buffer.h"
#include "dict.h"
#include "pebble.h"
#include "settings_defs.h"
#include "vector.h"
#include "vibes.h"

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

  MainTimeStyle mainTimeStyle;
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

class Settings {
 public:
  Settings();
  const ClaySettings &data() const { return conf_; }
  status_t load() { return conf_.load(); }
  status_t save() { return conf_.save(); }
  bool ProcessMessage(Dict *dict) {
    auto r = conf_.ProcessMessage(dict);
    NotifySubscribers();
    return r;
  }
  InfoSlotConfig SlotConfig(InfoSlot slot) const {
    return conf_.SlotConfig(slot);
  }
  char TemperatureUnit() const { return conf_.TemperatureUnit(); }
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
  ClaySettings conf_;
};
