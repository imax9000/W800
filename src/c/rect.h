#pragma once

#include <cstdint>

#include "pebble.h"

class Rect : public GRect {
 public:
  constexpr Rect() : Rect(0, 0, 0, 0) {}
  constexpr Rect(int16_t x, int16_t y, int16_t w, int16_t h) {
    origin = {x, y};
    size = {w, h};
  }
  constexpr Rect(const GRect &r) { *((GRect *)this) = r; }

  bool operator==(const Rect &other) const { return grect_equal(this, &other); }
  bool operator!=(const Rect &other) const { return !operator==(other); }

  Rect Crop(int32_t px) const { return grect_crop(*this, px); }
  Rect Grow(int32_t px) const { return Crop(-px); }
  Rect Inset(GEdgeInsets insets) const { return grect_inset(*this, insets); }
  Rect Inset(int16_t all) const { return Inset(GEdgeInsets(all)); }
  Rect Inset(int16_t vertical, int16_t horizontal) const {
    return Inset(GEdgeInsets(vertical, horizontal));
  }
  Rect Inset(int16_t top, int16_t right, int16_t bottom, int16_t left) const {
    return Inset(GEdgeInsets(top, right, bottom, left));
  }

  constexpr uint16_t left() const { return origin.x; }
  constexpr uint16_t top() const { return origin.y; }
  constexpr uint16_t right() const { return origin.x + size.w; }
  constexpr uint16_t bottom() const { return origin.y + size.h; }
};
