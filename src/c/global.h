#pragma once

#include "pebble.h"

// Persistent storage key
#define VERSION 81
#define SETTINGS_KEY 1
#define WEATHER_KEY 2

// Draws are referenced to these if the layout changes.
#if defined(PBL_RECT)
#define SCREENTOP 29
#define SCREENLEFT 4
#else
#define SCREENTOP 35
#define SCREENLEFT 22
#endif

void editTextLayer(TextLayer *layer, GRect location, GColor colour,
                   GColor background, GFont font, GTextAlignment alignment);
