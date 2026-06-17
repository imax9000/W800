#pragma once

#include "pebble.h"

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

  size_t strftime(const char *fmt, const struct tm *t) {
    return ::strftime(data_, capacity_, fmt, t);
  }
  size_t strnlen() const { return ::strnlen(data_, capacity_); }

  BufferView &toupper() {
    for (size_t i = 0; i < capacity_ && data_[i] != 0; i++) {
      if (data_[i] >= 'a' && data_[i] <= 'z') {
        data_[i] = data_[i] - 'a' + 'A';
      }
    }

    return *this;
  }

 private:
  char *data_;
  size_t capacity_;
};
