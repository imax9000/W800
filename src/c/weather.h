#pragma once

extern "C" {
#include <pebble.h>
}

#include "dict.h"

void save_weather();
void load_weather();
void clear_weather();
void get_weather();

void setWeatherData(TextLayer *layer, char *inBuf, unsigned char bufSize,
                    bool tap);

// Define our Weather data struct
struct WeatherData {
  unsigned char provider;
  unsigned long timeStamp;
  char tempCur[5];
  char tempMin[5];
  char tempMax[5];

  char sunset[6];
  char sunrise[6];

  char location[64];
  char condMain[32];  // unused
  char condDesc[32];
  char condForecast[32];

  int retryTimer;
  int retryCount;

  struct MessageKey {
    static uint32_t CurrentTemperature;
    static uint32_t MinTemperature;
    static uint32_t MaxTemperature;
    static uint32_t SunriseTime;
    static uint32_t SunsetTime;
    static uint32_t Location;
    static uint32_t Provider;
    static uint32_t ForecastConditions;
    static uint32_t MainConditions;  // value is unused
    static uint32_t CurrentConditions;
  };

  bool ProcessMessage(Dict *dict);
};
extern WeatherData weather;
