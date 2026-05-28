#pragma once

extern "C" {
#include <pebble.h>
}

extern bool vibeTrigger;

void vibes_pwm(int8_t strength, uint16_t duration, bool twice);
void vibrate(int8_t style);
