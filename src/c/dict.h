#pragma once

#include <memory>
#include <optional>
#include <variant>

extern "C" {
#include <pebble.h>
}

class KVPair;

class Dict {
 public:
  class Iterator : public DictionaryIterator {
    friend class Dict;

   private:
    Iterator(DictionaryIterator* const);
    bool at_end() const;

   public:
    Iterator& operator++();
    Iterator operator++(int);
    bool operator==(const Iterator& other) const;
    bool operator!=(const Iterator& other) const { return !operator==(other); }
    KVPair operator*();
  };

  Dict(DictionaryIterator*);
  std::optional<KVPair> Find(const uint32_t key);

  Iterator begin();
  Iterator end();

 private:
  DictionaryIterator* iter_;
};

class KVPair {
 public:
  KVPair(Tuple*);

  enum ValueType {
    ByteArray = TUPLE_BYTE_ARRAY,
    String = TUPLE_CSTRING,
    Uint = TUPLE_UINT,
    Int = TUPLE_INT,

    Invalid = 255
  };

  uint32_t Key() const;
  ValueType Type() const;
  uint16_t Length() const;
  uint8_t* Data() const;

  std::optional<uint32_t> UintValue() const;
  std::optional<int32_t> IntValue() const;
  std::optional<char*> StringValue() const;

  std::optional<uint32_t> ToUint() const;
  std::optional<int32_t> ToInt() const;

 private:
  Tuple* tuple_;
};
