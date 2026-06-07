#include "dataslot.h"

DataSlot::~DataSlot() { provider_.Unsubscribe(this); }

void DataSlot::TapStateChanged(bool state) {
  tap_ = state;
  refreshLayer();
}

void DataSlot::SettingsChanged() {
  auto old_config = config_;
  config_ = settings_.SlotConfig(slot_);

  const bool config_changed =
      config_.Normal != old_config.Normal || config_.Tap != old_config.Tap;
  if (config_changed) {
    provider_.Unsubscribe(this);
    provider_.Subscribe(this, config_.Normal);
    if (config_.Tap != config_.Normal) {
      provider_.Subscribe(this, config_.Tap);
    }
  }

  if (config_changed) refreshLayer();
}

void DataSlot::DataChanged() {
  // TODO
}

void DataSlot::refreshLayer() {
  if (layer_ == NULL) {
    return;
  }
  // TODO
}
