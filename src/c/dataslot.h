#pragma once

#include "buffered_text_layer.h"
#include "dataprovider.h"
#include "pebble.h"
#include "settings.h"
#include "tapmonitor.h"

class DataSlot : public DataProvider::Subscriber,
                 public Settings::Subscriber,
                 public TapMonitor::Subscriber {
 public:
  DataSlot(InfoSlot slot, DataProvider& provider, Settings& settings,
           TapMonitor& tapMonitor);
  ~DataSlot();

  typedef void (*UpdateCallback)(BufferedTextLayer*, DataSource);

  void SetLayer(BufferedTextLayer* layer);
  void SetUpdateCallback(UpdateCallback);
  bool disabled() const;
  virtual void TapStateChanged(bool);
  virtual void SettingsChanged();
  virtual void DataChanged();

 private:
  DataSource CurrentSource() const;
  void refreshLayer();

 private:
  InfoSlot slot_;
  bool tap_;
  InfoSlotConfig config_;
  BufferedTextLayer* layer_;
  DataProvider& provider_;
  Settings& settings_;
  TapMonitor& tm_;
  UpdateCallback update_callback_;
};
