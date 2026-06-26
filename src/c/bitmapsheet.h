#pragma once

#include <initializer_list>
#include <map>

#include "pebble.h"
#include "rect.h"

template <typename ID>
class BitmapSheet {
 public:
  BitmapSheet(int resource_id, std::initializer_list<std::pair<ID, Rect>> spec)
      : sheet_(resource_id), null_(sheet_, GRectZero) {
    for (const auto& entry : spec) {
      config_[entry.first] = entry.second;
    }
  }

  SubBitmap& Get(ID id) {
    auto existing = chunks_.find(id);
    if (existing != chunks_.end()) {
      return existing->second;
    }

    auto rect = config_.find(id);
    if (rect != config_.end()) {
      chunks_.try_emplace(id, sheet_, rect->second);
      return chunks_.find(id)->second;
    }

    return null_;
  }

  operator GBitmap*() { return sheet_; }
  operator const GBitmap*() const { return sheet_; }

 private:
  Bitmap sheet_;
  SubBitmap null_;
  std::map<ID, Rect> config_;
  std::map<ID, SubBitmap> chunks_;
};
