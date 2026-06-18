#pragma once

#include <array>
#include <cstdint>

#include "buffer.h"
#include "debug.h"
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
  constexpr Rect(GPoint o, GSize sz) {
    origin = o;
    size = sz;
  }
  constexpr Rect(const GRect &r) { *((GRect *)this) = r; }

  bool operator==(const Rect &other) const { return grect_equal(this, &other); }
  bool operator!=(const Rect &other) const { return !operator==(other); }

  constexpr Rect Crop(int32_t px) const {
    return Rect(origin.x + px, origin.y + px, size.w - 2 * px, size.h - 2 * px);
  }
  constexpr Rect CropLeft(int32_t px) const {
    return Rect(origin.x + px, origin.y, size.w - px, size.h);
  }
  constexpr Rect CropRight(int32_t px) const {
    return Rect(origin.x, origin.y, size.w - px, size.h);
  }
  constexpr Rect CropTop(int32_t px) const {
    return Rect(origin.x, origin.y + px, size.w, size.h - px);
  }
  constexpr Rect CropBottom(int32_t px) const {
    return Rect(origin.x, origin.y, size.w, size.h - px);
  }
  constexpr Rect Grow(int32_t px) const { return Crop(-px); }
  constexpr Rect GrowLeft(int32_t px) const { return CropLeft(-px); }
  constexpr Rect GrowRight(int32_t px) const { return CropRight(-px); }
  constexpr Rect GrowTop(int32_t px) const { return CropTop(-px); }
  constexpr Rect GrowBottom(int32_t px) const { return CropBottom(-px); }

  constexpr Rect Translate(int32_t dx, int32_t dy) const {
    return Rect(origin.x + dx, origin.y + dy, size);
  }
  constexpr Rect Translate(GPoint p) const {
    return Rect(origin.x + p.x, origin.y + p.y, size);
  }
  constexpr Rect RelativeTo(const Rect &parent) const {
    return Rect(origin.x - parent.origin.x, origin.y - parent.origin.y, size);
  }
  constexpr Rect NewWithSize(GSize new_size) const {
    return Rect(origin, new_size);
  }
  constexpr Rect SetWidth(int32_t w) const { return Rect(origin, w, size.h); }
  constexpr Rect SetHeight(int32_t h) const { return Rect(origin, size.w, h); }
  constexpr Rect MoveTo(GPoint p) const { return Rect(p, size); }

  Rect Align(const Rect &inside_of, GAlign align, bool clip = true) const {
    Rect r = *this;
    grect_align(&r, &inside_of, align, clip);
    return r;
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

  template <int... H>
  constexpr std::array<Rect, sizeof...(H)> VSplit() const {
    std::array<int, sizeof...(H)> sizes = {H...};
    int remaining = size.h;
    int count_auto = 0;
    for (const auto &h : sizes) {
      if (h < 0) count_auto++;
      if (h > 0) remaining -= h;
    }
    if (count_auto > 0) {
      for (auto &h : sizes) {
        if (h < 0) {
          h = remaining / count_auto;
        }
      }
    }
    std::array<Rect, sizeof...(H)> r;
    int offset = 0;
    for (size_t i = 0; i < sizes.size(); i++) {
      r[i] = Rect(origin.x, origin.y + offset, size.w, sizes[i]);
      offset += sizes[i];
    }
    return r;
  }
  template <int... W>
  constexpr std::array<Rect, sizeof...(W)> HSplit() const {
    std::array<int, sizeof...(W)> sizes = {W...};
    int remaining = size.w;
    int count_auto = 0;
    for (const auto &w : sizes) {
      if (w < 0) count_auto++;
      if (w > 0) remaining -= w;
    }
    if (count_auto > 0) {
      for (auto &w : sizes) {
        if (w < 0) {
          w = remaining / count_auto;
        }
      }
    }
    std::array<Rect, sizeof...(W)> r;
    int offset = 0;
    for (size_t i = 0; i < sizes.size(); i++) {
      r[i] = Rect(origin.x + offset, origin.y, sizes[i], size.h);
      offset += sizes[i];
    }
    return r;
  }

  constexpr uint16_t left() const { return origin.x; }
  constexpr uint16_t top() const { return origin.y; }
  constexpr uint16_t right() const { return origin.x + size.w; }
  constexpr uint16_t bottom() const { return origin.y + size.h; }

  const Rect &Dump(const char *s) const {
    DEBUG_LOG("Rect[%s]: {x=%d, y=%d, w=%d, h=%d}", s, origin.x, origin.y,
              size.w, size.h);
    return *this;
  }

  BufferView &ToString(BufferView &buf) const {
    snprintf(buf.data(), buf.capacity(),
             "{x=%d\ty=%d\tw=%d\th=%d\tx+w=%d\ty+h=%d\t}", origin.x, origin.y,
             size.w, size.h, origin.x + size.w, origin.y + size.h);
    return buf;
  }
};
