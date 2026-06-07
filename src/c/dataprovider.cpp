#include "dataprovider.h"

#include "global.h"
#include "settings.h"
#include "weather.h"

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

void DataProvider::GetData(DataSource source, BufferView& buf, InfoSlot slot) {
  time_t t = time(NULL);
  tm* timestamp = localtime(&t);
  switch (source) {
    case DataSource::Blank:
    case DataSource::Disabled:
      buf.data()[0] = '\0';
      return;

    case DataSource::DayOfWeek:
      strftime(buf.data(), buf.capacity(), "%a", timestamp);
      return;
    case DataSource::MonthName:
      strftime(buf.data(), buf.capacity(), "%b", timestamp);
      return;
    case DataSource::Date:
      buf = getDateString(slot == InfoSlot::FourChar, 0);
      return;
    case DataSource::Year:
      strftime(buf.data(), buf.capacity(), "%Y", timestamp);
      return;

    case DataSource::BatteryLevel:
      switch (batteryCharge) {
        case 1:
          buf = "Chrg";
          return;
        case 2:
          buf = "Plug";
          return;
      }
      snprintf(buf.data(), buf.capacity(), "%3d%%", int(batteryLevel * 10));
      return;
    case DataSource::BatteryLevelNoPercentSign:
      switch (batteryCharge) {
        case 1:
          buf = "Chrg";
          return;
        case 2:
          buf = "Plug";
          return;
      }
      snprintf(buf.data(), buf.capacity(), "%3d", int(batteryLevel * 10));
      return;

    case DataSource::Steps:
      if (slot == InfoSlot::FourChar) {
        if (stepsValue < 10000) {
          snprintf(buf.data(), buf.capacity(), "%4d", (int)stepsValue);
        } else {
          snprintf(buf.data(), buf.capacity(), "%2d.%d",
                   (int)(stepsValue / 1000), (int)stepsValue / 100 % 10);
        }
        return;
      }
      snprintf(buf.data(), buf.capacity(), "%5d", (int)stepsValue);
      return;

    case DataSource::Heartrate:
      if (slot == InfoSlot::FourChar) {
        snprintf(buf.data(), buf.capacity(), "%3d", (int)bpmValue);
        return;
      }
      if (slot == InfoSlot::BottomLeft || slot == InfoSlot::TopLeft) {
        snprintf(buf.data(), buf.capacity(), "%c$%3d ", hrArrow, (int)bpmValue);
      } else {
        snprintf(buf.data(), buf.capacity(), " $%3d%c", (int)bpmValue, hrArrow);
      }
      return;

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
      strftime(buf.data(), buf.capacity(), "%d", timestamp);
      return;
    case DataSource::WeekNumber:
      strftime(buf.data(), buf.capacity(), "%U", timestamp);
      return;
    case DataSource::MonthNumber:
      strftime(buf.data(), buf.capacity(), "%m", timestamp);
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
  }
}
