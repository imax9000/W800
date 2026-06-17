#include "buffered_text_layer.h"

#include "debug.h"

BufferedTextLayer::BufferedTextLayer(size_t bufSize) : buf_size_(bufSize) {
  layer_ = text_layer_create(GRectZero);
  buffer_ = new char[bufSize];
  buffer_[0] = '\0';
  text_layer_set_text(layer_, buffer_);
}

BufferedTextLayer::~BufferedTextLayer() {
  text_layer_destroy(layer_);
  delete[] buffer_;
}

void BufferedTextLayer::UpdateText(BufferView& buf) {
  bool changed = false;
  const size_t len1 = strnlen(buffer_, buf_size_);
  const size_t len2 = strnlen(buf.data(), buf.capacity());
  if (len1 != len2) {
    changed = true;
  } else {
    changed = strncmp(buffer_, buf.data(), len1);
  }

  if (!changed) {
    DEBUG_LOG(
        "BufferedTextLayer[0x%08x]: new text is the same as the current one, "
        "skipping redraw",
        this);
    return;
  }
  DEBUG_LOG("BufferedTextLayer[0x%08x]: text updated \"%s\" -> \"%s\"", this,
            buffer_, buf.data());

  strncpy(buffer_, buf.data(), buf_size_ - 1);
  buffer_[buf_size_ - 1] = '\0';

  layer_mark_dirty(text_layer_get_layer(layer_));
}

BufferedTextLayer& BufferedTextLayer::Configure(GRect location, GColor colour,
                                                GColor background, GFont font,
                                                GTextAlignment alignment) {
  layer_set_frame(text_layer_get_layer(layer_), location);
  text_layer_set_text_color(layer_, colour);
  text_layer_set_background_color(layer_, background);
  text_layer_set_font(layer_, font);
  text_layer_set_text_alignment(layer_, alignment);
  return *this;
}
