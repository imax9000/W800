#pragma once

extern "C" {
#include <pebble.h>
}

class BufferView {
 public:
  BufferView(char *p, size_t cap) : data_(p), capacity_(cap) {}

  operator char *() { return data_; }
  operator const char *() const { return data_; }

  char *data() { return data_; }
  size_t capacity() { return capacity_; }

  BufferView &operator=(const char *s) {
    strncpy(data_, s, capacity_);
    data_[capacity_ - 1] = '\0';
    return *this;
  }

 private:
  char *data_;
  size_t capacity_;
};
