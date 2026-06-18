#pragma once

extern "C" {
#include <pebble.h>
}

template <auto constructor, auto destructor>
class Wrap;

template <typename T, typename... Args, auto (*constructor)(Args...)->T,
          auto destructor>
class Wrap<constructor, destructor> {
 private:
  T value_;

 public:
  Wrap(Args... args) { value_ = constructor(args...); }
  ~Wrap() { destructor(value_); }
  Wrap(Wrap const&) = delete;
  void operator=(Wrap const&) = delete;

  operator T() { return value_; }
  operator const T() const { return value_; }
};

typedef Wrap<fonts_load_custom_font, fonts_unload_custom_font> Font;
typedef Wrap<gbitmap_create_with_resource, gbitmap_destroy> Bitmap;
typedef Wrap<gbitmap_create_as_sub_bitmap, gbitmap_destroy> SubBitmap;
typedef Wrap<bitmap_layer_create, bitmap_layer_destroy> BitmapLayerWrapper;
typedef Wrap<layer_create_with_data, layer_destroy> LayerWithData;

// Just to not have to cast int back to TimeUnits.
inline TimeUnits operator|(TimeUnits a, TimeUnits b) {
  return TimeUnits(int(a) | int(b));
}
inline TimeUnits& operator|=(TimeUnits& a, TimeUnits b) {
  a = a | b;
  return a;
}
