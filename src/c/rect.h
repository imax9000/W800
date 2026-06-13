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
  constexpr Rect(int16_t x, int16_t y, GSize sz) {
    origin = {x, y};
    size = sz;
  }
  constexpr Rect(GPoint o, int16_t w, int16_t h) {
    origin = o;
    size = {w, h};
  }
  constexpr Rect(const GRect &r) { *((GRect *)this) = r; }

  bool operator==(const Rect &other) const { return grect_equal(this, &other); }
  bool operator!=(const Rect &other) const { return !operator==(other); }

  constexpr Rect Crop(int32_t px) const {
    return Rect(origin.x + px, origin.y + px, size.w - 2 * px, size.h - 2 * px);
  }
  constexpr Rect Grow(int32_t px) const { return Crop(-px); }

  constexpr Rect Translate(int32_t dx, int32_t dy) const {
    return Rect(origin.x + dx, origin.y + dy, size);
  }

  constexpr Rect Inset(GEdgeInsets insets) const {
    auto w = size.w - insets.left - insets.right;
    auto h = size.h - insets.top - insets.bottom;
    if (h <= 0 || w <= 0) {
      return Rect();
    }
    return Rect(origin.x + insets.left, origin.y + insets.top, w, h);
  }
  constexpr Rect Inset(int16_t all) const { return Inset(GEdgeInsets(all)); }
  constexpr Rect Inset(int16_t vertical, int16_t horizontal) const {
    return Inset(GEdgeInsets(vertical, horizontal));
  }
  constexpr Rect Inset(int16_t top, int16_t right, int16_t bottom,
                       int16_t left) const {
    return Inset(GEdgeInsets(top, right, bottom, left));
  }

  constexpr uint16_t left() const { return origin.x; }
  constexpr uint16_t top() const { return origin.y; }
  constexpr uint16_t right() const { return origin.x + size.w; }
  constexpr uint16_t bottom() const { return origin.y + size.h; }
};
