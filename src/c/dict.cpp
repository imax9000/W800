#include "dict.h"

#include <cstdint>
#include <limits>

#include "debug.h"

using namespace std;

Dict::Dict(DictionaryIterator* iter) : iter_(iter) {}

optional<KVPair> Dict::Find(const uint32_t key) {
  DEBUG_LOG("Dict::Find(%d)", key);
  Tuple* t = dict_find(iter_, key);
  DEBUG_LOG("dict_find(%x, %d) = %x", iter_, key, t);
  if (t == NULL) {
    return {};
  }
  return {t};
}

KVPair::KVPair(Tuple* tuple) : tuple_(tuple) {}

uint32_t KVPair::Key() const { return tuple_->key; }
KVPair::ValueType KVPair::Type() const { return ValueType(tuple_->type); }
uint16_t KVPair::Length() const { return tuple_->length; }
uint8_t* KVPair::Data() const { return tuple_->value->data; }

optional<uint32_t> KVPair::UintValue() const {
  if (Type() != Uint) return {};
  switch (Length()) {
    case 1:
      return tuple_->value->uint8;
    case 2:
      return tuple_->value->uint16;
    case 4:
      return tuple_->value->uint32;
  }
  return {};
}

optional<int32_t> KVPair::IntValue() const {
  if (Type() != Int) return {};
  switch (Length()) {
    case 1:
      return tuple_->value->int8;
    case 2:
      return tuple_->value->int16;
    case 4:
      return tuple_->value->int32;
  }
  return {};
}

optional<char*> KVPair::StringValue() const {
  if (Type() != String) return {};
  return tuple_->value->cstring;
}

optional<uint32_t> KVPair::ToUint() const {
  switch (Type()) {
    case Uint:
      return UintValue();
    case Int: {
      auto v = IntValue();
      if (!v) return {};
      auto n = v.value();
      if (n < 0) return {};
      return n;
    }
    case String: {
      auto v = StringValue();
      if (!v) return {};
      uint32_t r = atoi(v.value());
      return r;
    }
    default:
      return {};
  }
}

optional<int32_t> KVPair::ToInt() const {
  switch (Type()) {
    case Int:
      return IntValue();
    case Uint: {
      auto v = UintValue();
      if (!v) return {};
      auto n = v.value();
      if (n > INT32_MAX) return {};
      return int32_t(n);
    }
    case String: {
      auto v = StringValue();
      if (!v) return {};
      int32_t r = atoi(v.value());
      return r;
    }
    default:
      return {};
  }
}

Dict::Iterator Dict::begin() {
  dict_read_first(iter_);
  return Iterator(iter_);
}

Dict::Iterator Dict::end() {
  iter_->cursor = (Tuple*)iter_->end;
  return Iterator(iter_);
}

Dict::Iterator::Iterator(DictionaryIterator* const iter)
    : DictionaryIterator(*iter) {}

Dict::Iterator& Dict::Iterator::operator++() {
  dict_read_next(this);
  return *this;
}

Dict::Iterator Dict::Iterator::operator++(int) {
  auto tmp = *this;
  dict_read_next(this);
  return tmp;
}

bool Dict::Iterator::at_end() const {
  if (cursor == NULL) return true;
  if (cursor >= end) return true;
  return false;
}

bool Dict::Iterator::operator==(const Iterator& other) const {
  if (at_end() && other.at_end()) return true;
  return dictionary == other.dictionary && cursor == other.cursor;
}

KVPair Dict::Iterator::operator*() { return KVPair(cursor); }
