#pragma once

extern "C" {
#include <pebble.h>
}

class Vibes {
 public:
  enum Pattern {
    None = 0,
    Short = 1,
    Medium = 2,
    Long = 3,
    DoubleShort = 4,
    DoubleMedium = 5,
    DoubleLong = 6,
    HourRomanNumeral = 7,
  };

  void Do(Pattern);
  bool InvokedRecently();

 private:
  void SchedulePWM(int8_t strength, uint16_t duration, bool twice);

  struct Timestamp {
    time_t seconds;
    uint16_t milliseconds;

    Timestamp SubtractMs(uint16_t) const;
    bool operator<(const Timestamp& other) const;
  };
  Timestamp last_vibration_ = {0, 0};

 public:
  static Vibes& GetInstance() {
    static Vibes instance;
    return instance;
  }
  Vibes(Vibes const&) = delete;
  void operator=(Vibes const&) = delete;

 private:
  Vibes() {}
};
