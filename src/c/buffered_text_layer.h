#pragma once

extern "C" {
#include <pebble.h>
}

#include "buffer.h"

class BufferedTextLayer {
 public:
  BufferedTextLayer(size_t bufSize);
  ~BufferedTextLayer();
  BufferedTextLayer(BufferedTextLayer const&) = delete;
  void operator=(BufferedTextLayer const&) = delete;

  operator TextLayer*() const { return layer_; }
  operator Layer*() const { return text_layer_get_layer(layer_); }

  void UpdateText(BufferView& buf);
  size_t size() const { return buf_size_; }

 private:
  size_t buf_size_;
  char* buffer_ = NULL;
  TextLayer* layer_ = NULL;
};
