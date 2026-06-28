#pragma once

#include <algorithm>
#include <array>
#include <cstdint>

#include "buffer.h"
#include "debug.h"
#include "pebble.h"

#pragma push_macro("GRect")
#undef GRect
using std::max;

class Rect : public GRect {
 public:
  constexpr Rect() : Rect(0, 0, 0, 0) {}
  constexpr Rect(int16_t x, int16_t y, int16_t w, int16_t h)
      : GRect({{x, y}, {w, h}}) {}
  constexpr Rect(int16_t x, int16_t y, GSize sz) : GRect({{x, y}, sz}) {}
  constexpr Rect(GPoint o, int16_t w, int16_t h) : GRect({o, {w, h}}) {}
  constexpr Rect(GPoint o, GSize sz) : GRect({o, sz}) {}
  constexpr Rect(const GRect &r) : GRect(r) {}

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

  constexpr Rect TakeLeft(int16_t px) const {
    return CropRight(max(0, size.w - px));
  }
  constexpr Rect TakeRight(int16_t px) const {
    return CropLeft(max(0, size.w - px));
  }
  constexpr Rect TakeTop(int16_t px) const {
    return CropBottom(max(0, size.h - px));
  }
  constexpr Rect TakeBottom(int16_t px) const {
    return CropTop(max(0, size.h - px));
  }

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

 private:
  struct SplitSpecifier {
    enum Type : uint8_t {
      Proportional = 0,
      Fixed = 1,
    };
    Type type : 8;
    uint32_t value : 24;
    constexpr SplitSpecifier(uint32_t v)
        : type(Type(v >> 24)), value(v & 0xFFFFFF) {}
    constexpr SplitSpecifier(Type t, uint32_t v)
        : type(t), value(v & 0xFFFFFF) {}
    constexpr operator uint32_t() { return (value & 0xFFFFFF) | (type << 24); }
  };

  friend constexpr uint32_t Fixed(uint32_t);
  friend constexpr uint32_t Parts(uint32_t);

  template <int16_t GSize::*dimension, int16_t GPoint::*coordinate,
            uint32_t... V>
  constexpr std::array<Rect, sizeof...(V)> SplitInternal() const {
    std::array<SplitSpecifier, sizeof...(V)> inputs = {V...};
    int32_t remaining = size.*dimension;
    uint32_t count_parts = 0;
    for (const auto &spec : inputs) {
      switch (spec.type) {
        case SplitSpecifier::Fixed:
          remaining -= spec.value;
          break;
        case SplitSpecifier::Proportional:
          count_parts += spec.value;
          break;
      }
    }
    std::array<int, sizeof...(V)> sizes = {};
    if (remaining < 0) remaining = 0;
    for (size_t i = 0; i < inputs.size(); i++) {
      SplitSpecifier spec = inputs[i];
      switch (spec.type) {
        case SplitSpecifier::Fixed:
          sizes[i] = spec.value;
          break;
        case SplitSpecifier::Proportional:
          // Try to properly round division result w/o resorting to
          // floating-point math. Multiply by 256 before division so that the
          // first bits of would-be-truncated fractional part are shifted into
          // the lowest 8 bits of the result. Then use those bits to decide if
          // the final result should be rounded up.
          auto tmp = 256 * remaining * spec.value / count_parts;
          sizes[i] = tmp / 256;
          if (tmp % 256 > 128) sizes[i]++;
          break;
      }
    }
    std::array<Rect, sizeof...(V)> r;
    int offset = 0;
    for (size_t i = 0; i < sizes.size(); i++) {
      r[i] = *this;
      r[i].origin.*coordinate = origin.*coordinate + offset;
      r[i].size.*dimension = sizes[i];
      offset += sizes[i];
    }
    return r;
  }

 public:
  template <uint32_t... H>
  constexpr std::array<Rect, sizeof...(H)> VSplit() const {
    return SplitInternal<&GSize::h, &GPoint::y, H...>();
  }
  template <uint32_t... W>
  constexpr std::array<Rect, sizeof...(W)> HSplit() const {
    return SplitInternal<&GSize::w, &GPoint::x, W...>();
  }

  template <int16_t px>
  constexpr Rect TakeVMiddle() const;
  template <int16_t px>
  constexpr Rect TakeHMiddle() const;

  constexpr uint16_t left() const { return origin.x; }
  constexpr uint16_t top() const { return origin.y; }
  constexpr uint16_t right() const { return origin.x + size.w; }
  constexpr uint16_t bottom() const { return origin.y + size.h; }

  constexpr GPoint top_left() const { return origin; }
  constexpr GPoint top_right() const { return {right(), top()}; }
  constexpr GPoint bottom_left() const { return {left(), bottom()}; }
  constexpr GPoint bottom_right() const { return {right(), bottom()}; }

  const Rect &Dump(const char *s) const {
    DEBUG_LOG("Rect[%s]: {x=%d, y=%d, w=%d, h=%d, x+w=%d, y+h=%d}", s, origin.x,
              origin.y, size.w, size.h, origin.x + size.w, origin.y + size.h);
    return *this;
  }

  BufferView &ToString(BufferView &buf) const {
    snprintf(buf.data(), buf.capacity(),
             "{x=%d\ty=%d\tw=%d\th=%d\tx+w=%d\ty+h=%d\t}", origin.x, origin.y,
             size.w, size.h, origin.x + size.w, origin.y + size.h);
    return buf;
  }
};

#pragma pop_macro("GRect")

inline constexpr uint32_t Fixed(uint32_t v) {
  return Rect::SplitSpecifier(Rect::SplitSpecifier::Fixed, v);
}

inline constexpr uint32_t Parts(uint32_t v) {
  return Rect::SplitSpecifier(Rect::SplitSpecifier::Proportional, v);
}

inline constexpr uint32_t AllRemaining() { return Parts(1); }

template <int16_t px>
constexpr Rect Rect::TakeVMiddle() const {
  return VSplit<Parts(1), Fixed(px), Parts(1)>()[1];
}
template <int16_t px>
constexpr Rect Rect::TakeHMiddle() const {
  return HSplit<Parts(1), Fixed(px), Parts(1)>()[1];
}
