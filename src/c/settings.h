#pragma once

extern "C" {
#include <pebble.h>
}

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
  unsigned char infoLeftData;
  unsigned char infoRightData;
  unsigned char infoLeftDataTap;
  unsigned char infoRightDataTap;

  unsigned char bottomStyle;
  unsigned char bottomLeftData;
  unsigned char bottomRightData;
  unsigned char bottomLeftDataTap;
  unsigned char bottomRightDataTap;

  unsigned char brandingStyle;
  unsigned char brandingLogo;
  unsigned char brandingTop;
  unsigned char brandingBottom;
  unsigned char brandingLabel;
  bool toggleBold;

  unsigned char fourData;
  unsigned char fourDataTap;
  unsigned char fourCaps;
  unsigned char toggleLabelStyle;
  unsigned char batteryStyle;

  unsigned char weatherBoxTop;
  unsigned char weatherBoxBottom;
  unsigned char weatherBoxTopTap;
  unsigned char weatherBoxBottomTap;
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
