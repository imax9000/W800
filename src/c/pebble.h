#pragma once

extern "C" {
#include <pebble.h>
}

template <typename F>
class FunctionInfo;

template <typename T, typename... Args>
class FunctionInfo<T (*)(Args...)> {
 public:
  using return_type = T;
};

template <auto constructor, auto destructor>
class Wrap {
 private:
  using constructor_info = FunctionInfo<decltype(constructor)>;
  using T = typename constructor_info::return_type;

  T value_;

 public:
  template <typename... Args>
  Wrap(Args... args) {
    value_ = constructor(args...);
  }
  ~Wrap() { destructor(value_); }
  Wrap(Wrap const&) = delete;
  void operator=(Wrap const&) = delete;

  operator T() { return value_; }
  operator const T() const { return value_; }
};

typedef Wrap<fonts_load_custom_font, fonts_unload_custom_font> Font;

// Just to not have to cast int back to TimeUnits.
inline TimeUnits operator|(TimeUnits a, TimeUnits b) {
  return TimeUnits(int(a) | int(b));
}
inline TimeUnits& operator|=(TimeUnits& a, TimeUnits b) {
  a = a | b;
  return a;
}
