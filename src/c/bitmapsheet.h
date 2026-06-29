#pragma once

#include <initializer_list>

#include "pebble.h"
#include "rect.h"
#include "vector.h"

template <typename ID>
class BitmapSheet {
 public:
  BitmapSheet(int resource_id, std::initializer_list<std::pair<ID, Rect>> spec)
      : sheet_(resource_id) {
    int max = 0;

    for (const auto& entry : spec) {
      if (int(entry.first) > max) {
        max = int(entry.first);
      }
    }

    chunks_.resize(max + 1, NULL);
    for (const auto& entry : spec) {
      int i = int(entry.first);
      chunks_[i] = gbitmap_create_as_sub_bitmap(sheet_, entry.second);
    }
  }

  GBitmap* Get(ID id) {
    if (int(id) < chunks_.size()) {
      return chunks_[int(id)];
    }
    return NULL;
  }

  operator GBitmap*() { return sheet_; }
  operator const GBitmap*() const { return sheet_; }

 private:
  Bitmap sheet_;
  Vector<GBitmap*> chunks_;
};
