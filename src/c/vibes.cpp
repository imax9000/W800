#include "vibes.h"

#include "global.h"
#include "pebble.h"
#include "settings.h"

static const uint32_t romanVibes[][7] = {
    {0, 0, 0, 0, 0, 0, 0},
    {120, 0, 0, 0, 0, 0, 0},
    {120, 100, 120, 0, 0, 0, 0},
    {120, 100, 120, 100, 120, 0, 0},
    {120, 100, 320, 0, 0, 0, 0},
    {320, 0, 0, 0, 0, 0, 0},
    {320, 100, 120, 0, 0, 0, 0},
    {320, 100, 120, 100, 120, 0, 0},
    {320, 100, 120, 100, 120, 100, 120},
    {120, 100, 320, 120, 320, 0, 0},
    {320, 120, 320, 0, 0, 0, 0},
    {320, 120, 320, 100, 120, 0, 0},
    {320, 120, 320, 100, 120, 100, 120},
};

Vibes::Timestamp Vibes::Timestamp::SubtractMs(uint16_t ms) const {
  uint16_t whole, fractional;
  fractional = ms % 1000;
  whole = (ms - fractional) / 1000;

  Timestamp result = *this;
  result.seconds -= whole;
  if (fractional > result.milliseconds) {
    result.seconds--;
    result.milliseconds += 1000;
  }
  result.milliseconds -= fractional;
  return result;
}

bool Vibes::Timestamp::operator<(const Vibes::Timestamp& other) const {
  // Assuming the timestamps are always normalized (milliseconds < 1000).
  if (this->seconds != other.seconds) {
    return this->seconds < other.seconds;
  }
  return this->milliseconds < other.milliseconds;
}

bool Vibes::InvokedRecently() {
  const unsigned int interval_ms = 1000;

  if (last_vibration_.seconds == 0) {
    // Do() was never invoked.
    return false;
  }

  Timestamp now;
  time_ms(&now.seconds, &now.milliseconds);
  if (now.SubtractMs(interval_ms) < last_vibration_) {
    return true;
  }

  return false;
}

// Handles the vibrations
void Vibes::Do(Pattern style) {
  if (quiet_time_is_active()) {
    return;
  }

  switch (style) {
    case Pattern::Short:
      SchedulePWM(settings_.data().vibeStrength, 150, 0);
      break;
    case Pattern::Medium:
      SchedulePWM(settings_.data().vibeStrength, 300, 0);
      break;
    case Pattern::Long:
      SchedulePWM(settings_.data().vibeStrength, 500, 0);
      break;
    case Pattern::DoubleShort:
      SchedulePWM(settings_.data().vibeStrength, 150, 1);
      break;
    case Pattern::DoubleMedium:
      SchedulePWM(settings_.data().vibeStrength, 300, 1);
      break;
    case Pattern::DoubleLong:
      SchedulePWM(settings_.data().vibeStrength, 500, 1);
      break;
    case Pattern::HourRomanNumeral: {
      time_t temp = time(NULL);
      struct tm* tick_time = localtime(&temp);
      // tm_hour is [0, 23], we need [1, 12].
      unsigned int hour = (tick_time->tm_hour % 12) + 1;
      if (hour >= ARRAY_LENGTH(romanVibes)) {
        break;
      }
      VibePattern hourPat = {
          .durations = romanVibes[hour],
          .num_segments = ARRAY_LENGTH(romanVibes[hour]),
      };
      vibes_enqueue_custom_pattern(hourPat);
      break;
    }
    default:
      // Don't update last_vibration_ if we didn't actually
      // do any vibration.
      return;
  }

  time_ms(&last_vibration_.seconds, &last_vibration_.milliseconds);
}

const size_t kMaxPWMSegments = 100;

// vibes_enqueue_custom_pattern() retains a pointer to this, so it must not be
// deallocated when SchedulePWM() returns.
static uint32_t pwm_segments[kMaxPWMSegments];

// Creates a custom Vibe pattern that emulates a strength setting
void Vibes::SchedulePWM(int8_t strength, uint16_t duration, bool twice) {
  // Ensure that FW is no longer reading from pwm_segments.
  vibes_cancel();

  strength = strength + 3;
  uint32_t totalSegments = 0;
  if (strength >= 10) {
    if (twice) {
      pwm_segments[0] = duration / 2;
      pwm_segments[1] = duration / 3;
      pwm_segments[2] = duration / 2;
      totalSegments = 3;
    } else {
      pwm_segments[0] = duration;
      totalSegments = 1;
    }
  } else {
    // Clamp duration to max allowed value.
    if (duration > 500) duration = 500;

    // Simulate lower vibration strength with PWM:
    // split into 10ms intervals, vibrate for `strength` ms,
    // idle for `10 - strength` ms.

    const auto on = strength;
    const auto off = 10 - strength;
    uint16_t intervals = duration / 10;
    if (intervals * 2 > kMaxPWMSegments) {
      intervals = kMaxPWMSegments / 2;
    }
    totalSegments = intervals * 2;
    for (int i = 0; i < intervals; i++) {
      pwm_segments[i * 2] = on;
      pwm_segments[i * 2 + 1] = off;
    }

    if (twice) {
      // Insert `duration / 3` pause in the middle.
      // Odd index values are "off" durations, so just replace one of them with
      // a longer pause.
      pwm_segments[(intervals / 2) + 1] = duration / 3;
    }
  }
  VibePattern pwm_pat = {.durations = pwm_segments,
                         .num_segments = totalSegments};
  vibes_enqueue_custom_pattern(pwm_pat);
}
