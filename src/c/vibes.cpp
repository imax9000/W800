#include "vibes.h"

extern "C" {
#include <pebble.h>
}

#include "global.h"
#include "settings.h"

bool vibeTrigger = 0;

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

// App timer that disables tap triggering when vibrating
void timout_timer_handler(void *context) { vibeTrigger = false; }

// Handles the vibrations
void vibrate(int8_t style) {
  vibeTrigger = true;
  app_timer_register(1000, timout_timer_handler, NULL);

  quietTimeState = quiet_time_is_active();
  if (!quietTimeState) {
    switch (style) {
      case 1:
        vibes_pwm(conf.vibeStrength, 150, 0);
        break;
      case 2:
        vibes_pwm(conf.vibeStrength, 300, 0);
        break;
      case 3:
        vibes_pwm(conf.vibeStrength, 500, 0);
        break;
      case 4:
        vibes_pwm(conf.vibeStrength, 150, 1);
        break;
      case 5:
        vibes_pwm(conf.vibeStrength, 300, 1);
        break;
      case 6:
        vibes_pwm(conf.vibeStrength, 500, 1);
        break;
      case 7:;
        {
          time_t temp = time(NULL);
          struct tm *tick_time = localtime(&temp);
          char hour[4];
          strftime(hour, sizeof(hour), "%I", tick_time);
          VibePattern hourPat = {
              .durations = romanVibes[atoi(hour)],
              .num_segments = ARRAY_LENGTH(romanVibes[atoi(hour)]),
          };
          vibes_enqueue_custom_pattern(hourPat);
          break;
        }
      default:
        break;
    }
  }
}

// Creates a custom Vibe pattern that emulates a strength setting
void vibes_pwm(int8_t strength, uint16_t duration, bool twice) {
  uint32_t pwm_segments[100];
  strength = strength + 3;
  uint8_t totalSegments = 0;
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
    totalSegments = (int)duration / 5;
    uint8_t currentSegment = 0;
    for (int i = 0; i < (int)duration / 10; i++) {
      pwm_segments[currentSegment] = strength;
      if ((twice == 1) && (i == totalSegments / 4))
        pwm_segments[currentSegment + 1] = (int)duration / 3;
      else
        pwm_segments[currentSegment + 1] = 10 - strength;
      currentSegment = currentSegment + 2;
    }
  }
  vibes_cancel();
  VibePattern pwm_pat = {.durations = pwm_segments,
                         .num_segments = totalSegments};
  vibes_enqueue_custom_pattern(pwm_pat);
}
