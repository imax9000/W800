#include "dataslot.h"

#include <memory>

#include "c/settings_defs.h"
#include "debug.h"
#include "settings.h"

#if DEBUG
const char* slotName(InfoSlot slot) {
  switch (slot) {
    case InfoSlot::TopBranding:
      return "TopBranding";
    case InfoSlot::BottomBranding:
      return "BottomBranding";
    case InfoSlot::TopLeft:
      return "TopLeft";
    case InfoSlot::TopRight:
      return "TopRight";
    case InfoSlot::BottomLeft:
      return "BottomLeft";
    case InfoSlot::BottomRight:
      return "BottomRight";
    case InfoSlot::BottomJoined:
      return "BottomJoined";
    case InfoSlot::FourChar:
      return "FourChar";
  }
  static char tmp[8];
  snprintf(tmp, sizeof(tmp), "%d", int(slot));
  return tmp;
}

const char* sourceName(DataSource s) {
  switch (s) {
    case DataSource::Disabled:
      return "Disabled";
    case DataSource::DayOfWeek:
      return "DayOfWeek";
    case DataSource::MonthName:
      return "MonthName";
    case DataSource::Date:
      return "Date";
    case DataSource::Year:
      return "Year";
    case DataSource::BatteryLevel:
      return "BatteryLevel";
    case DataSource::BatteryLevelNoPercentSign:
      return "BatteryLevelNoPercentSign";
    case DataSource::Steps:
      return "Steps";
    case DataSource::Heartrate:
      return "Heartrate";
    case DataSource::WeatherCurrentTemperature:
      return "WeatherCurrentTemperature";
    case DataSource::SunriseTime:
      return "SunriseTime";
    case DataSource::SunsetTime:
      return "SunsetTime";
    case DataSource::DayOfMonth:
      return "DayOfMonth";
    case DataSource::WeekNumber:
      return "WeekNumber";
    case DataSource::MonthNumber:
      return "MonthNumber";

    case DataSource::Location:
      return "Location";
    case DataSource::Temperatures:
      return "Temperatures";
    case DataSource::CurrentWeather:
      return "CurrentWeather";
    case DataSource::ForecastWeather:
      return "ForecastWeather";
    case DataSource::SunriseSunsetTimes:
      return "SunriseSunsetTimes";

    case DataSource::LocationAndTemps:
      return "LocationAndTemps";
    case DataSource::LocationAndCurrentWeather:
      return "LocationAndCurrentWeather";
    case DataSource::LocationAndForecastWeather:
      return "LocationAndForecastWeather";
    case DataSource::LocationAndSunriseSunsetTimes:
      return "LocationAndSunriseSunsetTimes";

    case DataSource::TempsAndLocation:
      return "TempsAndLocation";
    case DataSource::TempsAndCurrentWeather:
      return "TempsAndCurrentWeather";
    case DataSource::TempsAndForecastWeather:
      return "TempsAndForecastWeather";
    case DataSource::TempsAndSunriseSunsetTimes:
      return "TempsAndSunriseSunsetTimes";

    case DataSource::CurrentWeatherAndForecastWeather:
      return "CurrentWeatherAndForecastWeather";
    case DataSource::ForecastWeatherAndCurrentWeather:
      return "ForecastWeatherAndCurrentWeather";

    case DataSource::Fill:
      return "Fill";
    case DataSource::Blank:
      return "Blank";
  }
  static char tmp[8];
  snprintf(tmp, sizeof(tmp), "%d", int(s));
  return tmp;
}
#endif

DataSlot::DataSlot(InfoSlot slot, DataProvider& provider, Settings& settings,
                   TapMonitor& tapMonitor)
    : slot_(slot), provider_(provider), settings_(settings), tm_(tapMonitor) {
  settings_.Subscribe(this);
  config_ = settings_.SlotConfig(slot_);
  tm_.Subscribe(this);
  if (config_.Style != InfoSlotConfig::StyleHidden) {
    if (config_.Normal != DataSource::Disabled) {
      provider_.Subscribe(this, config_.Normal);
    }
    if (config_.Tap != config_.Normal && config_.Tap != DataSource::Disabled) {
      provider_.Subscribe(this, config_.Tap);
    }
  }
}

DataSlot::~DataSlot() { provider_.Unsubscribe(this); }

void DataSlot::TapStateChanged(bool state) {
  tap_ = state;
  refreshLayer();
}

void DataSlot::SetLayer(BufferedTextLayer* layer) {
  layer_ = layer;
  refreshLayer();
}

void DataSlot::SetUpdateCallback(UpdateCallback cb) {
  update_callback_ = cb;
  cb(layer_, CurrentSource());
}

void DataSlot::SettingsChanged() {
  auto old_config = config_;
  config_ = settings_.SlotConfig(slot_);

  const bool config_changed = config_ != old_config;
  DEBUG_LOG("DataSlot[%s]::SettingsChanged: config_changed=%d", slotName(slot_),
            int(config_changed));
  if (config_changed) {
    provider_.Unsubscribe(this);
    if (config_.Style != InfoSlotConfig::StyleHidden) {
      if (config_.Normal != DataSource::Disabled) {
        provider_.Subscribe(this, config_.Normal);
      }
      if (config_.Tap != config_.Normal &&
          config_.Tap != DataSource::Disabled) {
        provider_.Subscribe(this, config_.Tap);
      }
    }
  }

  if (config_changed) refreshLayer();
}

void DataSlot::DataChanged() { refreshLayer(); }

DataSource DataSlot::CurrentSource() const {
  if (config_.Style == InfoSlotConfig::StyleHidden) {
    return DataSource::Disabled;
  }
  if (tap_) {
    if (config_.Tap != DataSource::Disabled) return config_.Tap;
  }
  return config_.Normal;
}

bool DataSlot::disabled() const {
  return CurrentSource() == DataSource::Disabled;
}

void DataSlot::refreshLayer() {
  if (layer_ == NULL) {
    return;
  }

  auto src = CurrentSource();
  if (src == DataSource::Disabled) return;

  size_t len = config_.Style.MaxLength(slot_) + 1;
  if (len == 1) len = layer_->size();
  if (len > layer_->size()) len = layer_->size();

  std::unique_ptr<char[]> tmp(new char[len]);
  BufferView buf(tmp.get(), len);

  provider_.GetData(src, buf, slot_);
  if (config_.UpperCase) {
    buf.toupper();
  }

  DEBUG_LOG("DataSlot[%s,src=%s]::refreshLayer: text=\"%s\"", slotName(slot_),
            sourceName(src), buf.data());
  layer_->UpdateText(buf);

  if (update_callback_ != NULL) {
    update_callback_(layer_, src);
  }
}
