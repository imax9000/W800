#pragma once

#include "appmessage.h"
#include "dict.h"
#include "pebble.h"
#include "settings.h"
#include "vector.h"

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

  status_t load(Settings &conf);
  status_t save();
  void reset();
};
extern WeatherData weather;

class Weather : public AppMessage::ReadySubscriber,
                public Settings::Subscriber {
 public:
  Weather(Settings &settings);
  ~Weather();
  const WeatherData &data() const { return weather_; }
  WeatherData &data() { return weather_; }
  status_t load() { return weather_.load(settings_); }
  status_t save() { return weather_.save(); }
  void reset() { return weather_.reset(); }
  void RequestUpdate();
  bool ProcessMessage(Dict *dict);
  bool stale() const;

  virtual void SettingsChanged();
  virtual void PhoneReady();

  class Subscriber {
   public:
    virtual void WeatherUpdated() = 0;
  };

  void Subscribe(Subscriber *);
  void Unsubscribe(Subscriber *);

 private:
  void NotifySubscribers();
  static void InitMessageKeys();

  void ResetUpdateState();

  static void TimerCallback(void *);
  void OnRequestTimer();
  void OnErrorResponse();
  void OnSuccessfulUpdate(unsigned long);

  static int32_t RetryBackoffTime(int retry_count);
  int32_t SecondsUntilNextUpdate() const;

 private:
  WeatherData &weather_;
  Settings &settings_;

  bool phone_ready_ = false;

  Vector<Subscriber *> subscribers_;

  // Finite state machine for managing weather updates.
  enum UpdateState {
    Init,
    WaitingToSendScheduledRequest,
    WaitingForResponse,
  };
  UpdateState update_state_ = Init;
  AppTimer *update_timer_ = NULL;

  uint32_t update_interval_;
  int &retry_count_;
  static const int32_t kRequestTimeout = 30;
};
