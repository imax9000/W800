#include "dataslot.h"

#include <memory>

#include "debug.h"
#include "global.h"
#include "settings.h"

DataSlot::DataSlot(InfoSlot slot, DataProvider& provider, Settings& settings,
                   TapMonitor& tapMonitor)
    : slot_(slot), provider_(provider), settings_(settings), tm_(tapMonitor) {
  settings_.Subscribe(this);
  config_ = settings_.SlotConfig(slot_);
  tm_.Subscribe(this);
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

void DataSlot::SettingsChanged() {
  auto old_config = config_;
  config_ = settings_.SlotConfig(slot_);

  const bool config_changed = config_ != old_config;
  DEBUG_LOG("DataSlot[%d]::SettingsChanged: config_changed=%d", int(slot_),
            int(config_changed));
  if (config_changed) {
    provider_.Unsubscribe(this);
    provider_.Subscribe(this, config_.Normal);
    if (config_.Tap != config_.Normal) {
      provider_.Subscribe(this, config_.Tap);
    }
  }

  if (config_changed) refreshLayer();
}

void DataSlot::DataChanged() { refreshLayer(); }

DataSource DataSlot::CurrentSource() {
  if (tap_) {
    if (config_.Tap != DataSource::Disabled) return config_.Tap;
  }
  return config_.Normal;
}

void DataSlot::refreshLayer() {
  if (layer_ == NULL) {
    return;
  }

  auto src = CurrentSource();
  if (src == DataSource::Disabled) return;

  std::unique_ptr<char[]> tmp(new char[layer_->size()]);
  BufferView buf(tmp.get(), layer_->size());

  provider_.GetData(src, buf, slot_);
  if (config_.UpperCase) {
    upcase(buf.data());
  }

  DEBUG_LOG("DataSlot[%d,src=%d]::refreshLayer: text=\"%s\"", slot_, src,
            buf.data());
  layer_->UpdateText(buf);
}
