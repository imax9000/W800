#pragma once

#include "pebble.h"

template <typename T>
class Vector {
 public:
  Vector() {}
  ~Vector() {
    if (data_ != NULL) {
      free(data_);
    }
  }
  Vector(Vector const&) = delete;
  void operator=(Vector const&) = delete;

  class Iterator {
    friend class Vector<T>;

   private:
    Iterator(Vector<T>& vec, size_t index) : vec_(vec), index_(index) {}

   public:
    Iterator& operator++() {
      index_++;
      return *this;
    }
    Iterator operator++(int) {
      auto tmp = *this;
      index_++;
      return tmp;
    }
    bool operator==(const Iterator& other) const {
      if (&vec_ != &(other.vec_)) {
        return false;
      }
      return index_ == other.index_;
    }
    bool operator!=(const Iterator& other) const { return !operator==(other); }
    T& operator*() { return vec_.data_[index_]; }

   private:
    Vector<T>& vec_;
    size_t index_;
  };

  Iterator begin() { return Iterator(*this, 0); }
  Iterator end() { return Iterator(*this, size_); }
  size_t size() const { return size_; }
  T& operator[](size_t i) {
    if (i < size_) return data_[i];
    return data_[0];
  }

  void del(const T& v) {
    size_t pos = 0;
    for (size_t i = 0; i < size_; i++) {
      if (data_[i] != v) {
        data_[pos] = data_[i];
        pos++;
      }
    }
    size_ = pos;
  }

  void reserve(size_t n) {
    if (capacity_ >= n) {
      return;
    }
    if (data_ == NULL) {
      data_ = static_cast<T*>(calloc(n, sizeof(T)));
      capacity_ = n;
      return;
    }
    data_ = static_cast<T*>(realloc(data_, n * sizeof(T)));
    capacity_ = n;
    memset(data_ + size_, 0, (capacity_ - size_) * sizeof(T));
  }

  void resize(size_t n, T v) {
    reserve(n);
    size_ = n;
    for (size_t i = 0; i < n; i++) {
      data_[i] = v;
    }
  }

  void push_back(const T& v) {
    if (size_ + 1 > capacity_) {
      grow();
    }
    data_[size_] = v;
    size_++;
  }

 private:
  void grow() {
    size_t newCap = capacity_ + 16;
    if (capacity_ < 4)
      newCap = 4;
    else if (capacity_ < 16)
      newCap = capacity_ * 2;
    reserve(newCap);
  }

 private:
  T* data_ = NULL;
  size_t size_ = 0;
  size_t capacity_ = 0;
};
