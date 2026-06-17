#include "global.h"

#include "debug.h"
#include "mainwindow.h"
#include "settings.h"

// Static Buffers (One larger than max size to account for end char)
char s_bufferWeatherTop[64];
char s_bufferWeatherBottom[64];

// Helper function to edit text layers
void editTextLayer(TextLayer *layer, GRect location, GColor colour,
                   GColor background, GFont font, GTextAlignment alignment) {
  layer_set_frame(text_layer_get_layer(layer), location);
  text_layer_set_text_color(layer, colour);
  text_layer_set_background_color(layer, background);
  text_layer_set_font(layer, font);
  text_layer_set_text_alignment(layer, alignment);
  // return layer;
}
