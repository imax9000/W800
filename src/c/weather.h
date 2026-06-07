#pragma once

extern "C" {
#include <pebble.h>
}

#include "dict.h"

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
  status_t load();
  status_t save();
  void reset();
  void RequestUpdate();
};
extern WeatherData weather;

class Weather {
 public:
  Weather();
  const WeatherData &data() const { return weather; }
  status_t load() { return weather.load(); }
  status_t save() { return weather.save(); }
  void reset() { return weather.reset(); }
  void RequestUpdate() { weather.RequestUpdate(); }
  bool ProcessMessage(Dict *dict) { return weather.ProcessMessage(dict); }

 private:
  static void InitMessageKeys();
};
