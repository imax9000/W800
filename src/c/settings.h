#pragma once

extern "C" {
#include <pebble.h>
}

#include "infoslot.h"

struct ClaySettings {
 private:
  void reset();

 public:
  status_t load();
  status_t save();

  unsigned int version;
  bool showZero;
  bool enHealth;
  bool enWeather;
  unsigned char tapDuration;

  unsigned char btDCVibe;
  unsigned char btConVibe;
  unsigned char hourVibe;
  unsigned char vibeStrength;

  unsigned char mainTimeStyle;
  unsigned char dateStyle;

  unsigned char infoLeftStyle;
  unsigned char infoRightStyle;
  RegularDataSource infoLeftData;
  RegularDataSource infoRightData;
  RegularDataSource infoLeftDataTap;
  RegularDataSource infoRightDataTap;

  unsigned char bottomStyle;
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
