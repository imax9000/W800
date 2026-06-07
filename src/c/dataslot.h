#pragma once

extern "C" {
#include <pebble.h>
}

#include "buffered_text_layer.h"
#include "dataprovider.h"
#include "settings.h"
#include "tapmonitor.h"

class DataSlot : public DataProvider::Subscriber,
                 public Settings::Subscriber,
                 public TapMonitor::Subscriber {
 public:
  DataSlot(InfoSlot slot, DataProvider& provider, Settings& settings,
           TapMonitor& tapMonitor)
      : slot_(slot), provider_(provider), settings_(settings), tm_(tapMonitor) {
    settings_.Subscribe(this);
    tm_.Subscribe(this);
  }
  ~DataSlot();

  void SetLayer(BufferedTextLayer* layer) {
    layer_ = layer;
    refreshLayer();
  }
  virtual void TapStateChanged(bool);
  virtual void SettingsChanged();
  virtual void DataChanged();

 private:
  void refreshLayer();

 private:
  InfoSlot slot_;
  bool tap_;
  InfoSlotConfig config_;
  BufferedTextLayer* layer_;
  DataProvider& provider_;
  Settings& settings_;
  TapMonitor& tm_;
};
