#pragma once

extern "C" {
#include <pebble.h>
}

void save_weather();
void load_weather();
void clear_weather();
void get_weather();

void setWeatherData(TextLayer *layer, char *inBuf, unsigned char bufSize,
                    bool tap);

// Define our Weather data struct
typedef struct WeatherData {
  unsigned char provider;
  unsigned long timeStamp;
  char tempCur[5];
  char tempMin[5];
  char tempMax[5];

  char sunset[6];
  char sunrise[6];

  char location[64];
  char condMain[32];
  char condDesc[32];
  char condForecast[32];

  int retryTimer;
  int retryCount;
} WeatherData;
extern WeatherData weather;
