#include "dataprovider.h"

#include <bitset>

#include "eventmonitor.h"
#include "settings.h"
#include "weather.h"

template <Trigger... Args>
struct bits {
  static constexpr TriggerMask value = (... | (1 << int(Args)));
};

static const TriggerMask kDataTriggers[] = {
    [int(DataSource::Disabled)] = {},
    [int(DataSource::DayOfWeek)] = bits<Trigger::Date>::value,
    [int(DataSource::MonthName)] = bits<Trigger::Date>::value,
    [int(DataSource::Date)] = bits<Trigger::Date, Trigger::Settings>::value,
    [int(DataSource::Year)] = bits<Trigger::Date>::value,
    [int(DataSource::BatteryLevel)] = bits<Trigger::Battery>::value,
    [int(DataSource::BatteryLevelNoPercentSign)] =
        bits<Trigger::Battery>::value,
    [int(DataSource::Steps)] = bits<Trigger::Health>::value,
    [int(DataSource::Heartrate)] = bits<Trigger::Health>::value,
    [int(DataSource::WeatherCurrentTemperature)] =
        bits<Trigger::Weather, Trigger::Settings>::value,
    [int(DataSource::SunriseTime)] = bits<Trigger::Weather>::value,
    [int(DataSource::SunsetTime)] = bits<Trigger::Weather>::value,
    [int(DataSource::DayOfMonth)] = bits<Trigger::Date>::value,
    [int(DataSource::WeekNumber)] = bits<Trigger::Date>::value,
    [int(DataSource::MonthNumber)] = bits<Trigger::Date>::value,
    [int(DataSource::Location)] = bits<Trigger::Weather>::value,
    [int(DataSource::Temperatures)] =
        bits<Trigger::Weather, Trigger::Settings>::value,
    [int(DataSource::CurrentWeather)] = bits<Trigger::Weather>::value,
    [int(DataSource::ForecastWeather)] = bits<Trigger::Weather>::value,
    [int(DataSource::SunriseSunsetTimes)] = bits<Trigger::Weather>::value,
    [int(DataSource::LocationAndTemps)] =
        bits<Trigger::Weather, Trigger::Settings>::value,
    [int(DataSource::LocationAndCurrentWeather)] =
        bits<Trigger::Weather>::value,
    [int(DataSource::LocationAndForecastWeather)] =
        bits<Trigger::Weather>::value,
    [int(DataSource::LocationAndSunriseSunsetTimes)] =
        bits<Trigger::Weather>::value,
    [int(DataSource::TempsAndLocation)] =
        bits<Trigger::Weather, Trigger::Settings>::value,
    [int(DataSource::TempsAndCurrentWeather)] =
        bits<Trigger::Weather, Trigger::Settings>::value,
    [int(DataSource::TempsAndForecastWeather)] =
        bits<Trigger::Weather, Trigger::Settings>::value,
    [int(DataSource::TempsAndSunriseSunsetTimes)] =
        bits<Trigger::Weather, Trigger::Settings>::value,
    [int(DataSource::CurrentWeatherAndForecastWeather)] =
        bits<Trigger::Weather>::value,
    [int(DataSource::ForecastWeatherAndCurrentWeather)] =
        bits<Trigger::Weather>::value,
};

static const int kNumTriggerConfigs =
    sizeof(kDataTriggers) / sizeof(kDataTriggers[0]);

DataProvider::DataProvider(Settings& conf, Weather& weather, EventMonitor& em)
    : settings_(conf), weather_(weather), em_(em) {
  weather_.Subscribe(this);
  em_.Subscribe(static_cast<EventMonitor::BatterySubscriber*>(this));
  em_.Subscribe(static_cast<EventMonitor::HealthSubscriber*>(this));
  em_.Subscribe(this, DAY_UNIT);
}

DataProvider::~DataProvider() {
  em_.Unsubscribe(static_cast<EventMonitor::BatterySubscriber*>(this));
  em_.Unsubscribe(static_cast<EventMonitor::HealthSubscriber*>(this));
  em_.Unsubscribe(static_cast<EventMonitor::TimeSubscriber*>(this));
  weather_.Unsubscribe(this);
}

void DataProvider::Subscribe(Subscriber* sub, DataSource src) {
  subscribers_.push_back({sub, src});
}

void DataProvider::Unsubscribe(Subscriber* sub) {
  for (int i = subscribers_.size() - 1; i >= 0; i--) {
    if (subscribers_[i].subscriber == sub) {
      subscribers_.del(subscribers_[i]);
    }
  }
}

void DataProvider::NotifySubscribers(TriggerMask mask) {
  for (auto& sub : subscribers_) {
    if (int(sub.dataSource) >= kNumTriggerConfigs) continue;
    auto wanted = kDataTriggers[int(sub.dataSource)];
    if ((wanted & mask).any()) {
      sub.subscriber->DataChanged();
    }
  }
}

void DataProvider::SettingsChanged() { NotifySubscribers(Trigger::Settings); }

void DataProvider::WeatherUpdated() { NotifySubscribers(Trigger::Weather); }

void DataProvider::BatteryStateChanged(BatteryState) {
  NotifySubscribers(Trigger::Battery);
}

void DataProvider::HealthMetricsChanged(const HealthMetrics&) {
  NotifySubscribers(Trigger::Health);
}

void DataProvider::TimeTick(struct tm* t, TimeUnits units) {
  NotifySubscribers(Trigger::Date);
}

void DataProvider::GetData(DataSource source, BufferView& buf, InfoSlot slot) {
  tm* timestamp = em_.GetTime();
  switch (source) {
    case DataSource::Blank:
    case DataSource::Disabled:
      buf.data()[0] = '\0';
      return;

    case DataSource::DayOfWeek:
      buf.strftime("%a", timestamp);
      return;
    case DataSource::MonthName:
      buf.strftime("%b", timestamp);
      return;
    case DataSource::Date:
      settings_.data().dateStyle.FormatDate(buf, timestamp,
                                            buf.capacity() <= 5);
      return;
    case DataSource::Year:
      buf.strftime("%Y", timestamp);
      return;

    case DataSource::BatteryLevel: {
      auto bat = em_.GetBatteryState();
      switch (bat.status) {
        case BatteryState::Charging:
          buf = "Chrg";
          return;
        case BatteryState::PluggedIn:
          buf = "Plug";
          return;
        case BatteryState::Discharging:
          snprintf(buf.data(), buf.capacity(), "%3d%%", int(bat.level * 10));
          return;
      }
      return;
    }
    case DataSource::BatteryLevelNoPercentSign: {
      auto bat = em_.GetBatteryState();
      switch (bat.status) {
        case BatteryState::Charging:
          buf = "Chrg";
          return;
        case BatteryState::PluggedIn:
          buf = "Plug";
          return;
        case BatteryState::Discharging:
          snprintf(buf.data(), buf.capacity(), "%3d", int(bat.level * 10));
          return;
      }
      return;
    }

    case DataSource::Steps: {
#if defined(PBL_HEALTH)
      auto m = em_.GetHealthMetrics();
      if (slot == InfoSlot::FourChar) {
        if (m.steps_today < 10000) {
          snprintf(buf.data(), buf.capacity(), "%4d", (int)m.steps_today);
        } else {
          snprintf(buf.data(), buf.capacity(), "%2d.%d",
                   (int)(m.steps_today / 1000), (int)m.steps_today / 100 % 10);
        }
        return;
      }
      snprintf(buf.data(), buf.capacity(), "%5d", (int)m.steps_today);
#endif
      return;
    }
    case DataSource::Heartrate: {
#if defined(PBL_HEALTH)
      auto m = em_.GetHealthMetrics();
      if (slot == InfoSlot::FourChar) {
        snprintf(buf.data(), buf.capacity(), "%3d", (int)m.heart_rate);
        return;
      }
      char hrArrow = ' ';
      switch (m.heart_rate_change_direction) {
        case HealthMetrics::Increasing:
          hrArrow = ')';
          break;
        case HealthMetrics::Decreasing:
          hrArrow = '(';
          break;
        default:
          break;
      }
      if (slot == InfoSlot::BottomLeft || slot == InfoSlot::TopLeft) {
        snprintf(buf.data(), buf.capacity(), "%c$%3d ", hrArrow,
                 (int)m.heart_rate);
      } else {
        snprintf(buf.data(), buf.capacity(), " $%3d%c", (int)m.heart_rate,
                 hrArrow);
      }
#endif
      return;
    }

    case DataSource::WeatherCurrentTemperature: {
      char unit = settings_.TemperatureUnit();
      if (slot == InfoSlot::FourChar) {
        switch (unit) {
          case 'C':
            unit = '#';
            break;
          case 'F':
            unit = '@';
            break;
        }
      }
      snprintf(buf.data(), buf.capacity(), "%3s%c", weather_.data().tempCur,
               unit);
      return;
    }
    case DataSource::SunriseTime:
      snprintf(buf.data(), buf.capacity(), "%5.5s", weather_.data().sunrise);
      return;
    case DataSource::SunsetTime:
      snprintf(buf.data(), buf.capacity(), "%5.5s", weather_.data().sunset);
      return;
    case DataSource::DayOfMonth:
      settings_.data().dateStyle.FormatDay(buf, timestamp);
      return;
    case DataSource::WeekNumber:
      buf.strftime("%U", timestamp);
      return;
    case DataSource::MonthNumber:
      settings_.data().dateStyle.FormatMonth(buf, timestamp);
      return;

    case DataSource::Location:
      buf = weather_.data().location;
      return;
    case DataSource::Temperatures: {
      char unit[4] = {0};
      unit[0] = settings_.TemperatureUnit();
      if (unit[0] != 'K') strncpy(unit, "°", sizeof(unit) - 1);
      snprintf(buf.data(), buf.capacity(), "Lo %s%s   [ %s%s ]    Hi %s%s",
               weather_.data().tempMin, unit, weather_.data().tempCur, unit,
               weather_.data().tempMax, unit);
      return;
    }
    case DataSource::CurrentWeather:
      buf = weather_.data().condDesc;
      return;
    case DataSource::ForecastWeather:
      buf = weather_.data().condForecast;
      return;
    case DataSource::SunriseSunsetTimes:
      snprintf(buf.data(), buf.capacity(), "%s                   %s",
               weather_.data().sunrise, weather_.data().sunset);
      return;
    case DataSource::LocationAndTemps: {
      char unit[4] = {0};
      unit[0] = settings_.TemperatureUnit();
      if (unit[0] != 'K') strncpy(unit, "°", sizeof(unit) - 1);
      snprintf(buf.data(), buf.capacity(),
               "%.32s\nLo %s%s   [ %s%s ]    Hi %s%s", weather_.data().location,
               weather_.data().tempMin, unit, weather_.data().tempCur, unit,
               weather_.data().tempMax, unit);
      return;
    }
    case DataSource::LocationAndCurrentWeather:
      snprintf(buf.data(), buf.capacity(), "%.31s\n%s",
               weather_.data().location, weather_.data().condDesc);
      return;
    case DataSource::LocationAndForecastWeather:
      snprintf(buf.data(), buf.capacity(), "%.31s\n%s",
               weather_.data().location, weather_.data().condForecast);
      return;
    case DataSource::LocationAndSunriseSunsetTimes:
      snprintf(buf.data(), buf.capacity(), "%.32s\n%s                   %s",
               weather_.data().location, weather_.data().sunrise,
               weather_.data().sunset);
      return;
    case DataSource::TempsAndLocation: {
      char unit[4] = {0};
      unit[0] = settings_.TemperatureUnit();
      if (unit[0] != 'K') strncpy(unit, "°", sizeof(unit) - 1);
      snprintf(buf.data(), buf.capacity(),
               "Lo %s%s   [ %s%s ]    Hi %s%s\n%.32s", weather_.data().tempMin,
               unit, weather_.data().tempCur, unit, weather_.data().tempMax,
               unit, weather_.data().location);
      return;
    }
    case DataSource::TempsAndCurrentWeather: {
      char unit[4] = {0};
      unit[0] = settings_.TemperatureUnit();
      if (unit[0] != 'K') strncpy(unit, "°", sizeof(unit) - 1);
      snprintf(buf.data(), buf.capacity(), "Lo %s%s   [ %s%s ]    Hi %s%s\n%s",
               weather_.data().tempMin, unit, weather_.data().tempCur, unit,
               weather_.data().tempMax, unit, weather_.data().condDesc);
      return;
    }
    case DataSource::TempsAndForecastWeather: {
      char unit[4] = {0};
      unit[0] = settings_.TemperatureUnit();
      if (unit[0] != 'K') strncpy(unit, "°", sizeof(unit) - 1);
      snprintf(buf.data(), buf.capacity(), "Lo %s%s   [ %s%s ]    Hi %s%s\n%s",
               weather_.data().tempMin, unit, weather_.data().tempCur, unit,
               weather_.data().tempMax, unit, weather_.data().condForecast);
      return;
    }
    case DataSource::TempsAndSunriseSunsetTimes: {
      char unit[4] = {0};
      unit[0] = settings_.TemperatureUnit();
      if (unit[0] != 'K') strncpy(unit, "°", sizeof(unit) - 1);
      snprintf(buf.data(), buf.capacity(),
               "Lo %s%s   [ %s%s ]    Hi %s%s\n%s                  %s",
               weather_.data().tempMin, unit, weather_.data().tempCur, unit,
               weather_.data().tempMax, unit, weather_.data().sunrise,
               weather_.data().sunset);
      return;
    }
    case DataSource::CurrentWeatherAndForecastWeather:
      snprintf(buf.data(), buf.capacity(), "%s\n%s", weather_.data().condDesc,
               weather_.data().condForecast);
      return;
    case DataSource::ForecastWeatherAndCurrentWeather:
      snprintf(buf.data(), buf.capacity(), "%s\n%s",
               weather_.data().condForecast, weather_.data().condDesc);
      return;
    case DataSource::Fill:
      for (size_t i = 0; i < buf.capacity() - 1; i++) {
        buf.data()[i] = '8';
      }
      buf.data()[buf.capacity() - 1] = '\0';
      return;
  }
}
