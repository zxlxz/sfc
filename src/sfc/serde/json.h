#pragma once

#include "sfc/serde/mod.h"
#include "sfc/alloc.h"

namespace sfc::serde::json {

enum class Error {
  Success,
  InvalidToken,         // invalid token
  UnexpectedEof,        // unexpected end of file
  ExpectedComma,        // expected ','
  ExpectedColon,        // expected ':'
  ExpectedArrayBegin,   // expected '['
  ExpectedArrayEnd,     // expected ']'
  ExpectedObjectBegin,  // expected '{'
  ExpectedObjectEnd,    // expected '}'
  ExpectedNull,         // expected 'null'
  ExpectedBool,         // expected 'true' or 'false'
  ExpectedNumber,       // expected a number
  ExpectedString,       // expected a string
  InvalidNumber,        // invalid number format
  InvalidString,        // invalid string format (e.g. invalid escape sequence)
};
auto to_str(Error err) -> Str;

template <class T = Unit>
using Result = result::Result<T, Error>;

struct Serializer {
  fmt::Write _out;

 public:
  void serialize_null();
  void serialize_bool(bool val);
  void serialize_int(auto val);
  void serialize_flt(auto val);
  void serialize_str(Str val);
  void serialize_num(trait::num_ auto val);

  struct SerializeSeq;
  auto serialize_seq() -> SerializeSeq;

  struct SerializeObj;
  auto serialize_obj() -> SerializeObj;
  auto serialize_map() -> SerializeObj;
};

struct Serializer::SerializeSeq {
  Serializer& _ser;
  usize _count = 0;

 private:
  void serialize_imp();

 public:
  void finish();

  auto serialize_element(const auto& item) -> SerializeSeq& {
    this->serialize_imp();
    Serialize{item}.serialize(_ser);
    return *this;
  }
};

struct Serializer::SerializeObj {
  Serializer& _ser;
  usize _count{0};

 public:
  void finish();

  void serialize_key(Str key);

  void serialize_val(const auto& val) {
    Serialize{val}.serialize(_ser);
  }

  auto serialize_entry(Str key, const auto& val) -> SerializeObj& {
    this->serialize_key(key);
    this->serialize_val(val);
    return *this;
  }
};

struct Deserializer {
  using Error = json::Error;
  Str _buf;

 public:
 public:
  auto deserialize_null() -> Result<>;
  auto deserialize_bool() -> Result<bool>;

  template <class T>
  auto deserialize_int() -> Result<T>;

  template <class T>
  auto deserialize_flt() -> Result<T>;
  auto deserialize_str() -> Result<Str>;

  struct DeserializeSeq;
  auto as_seq() -> DeserializeSeq;

  struct DeserializeMap;
  auto as_map() -> DeserializeMap;

  struct DeserializeObj;
  auto as_obj() -> DeserializeObj;
};

struct Deserializer::DeserializeSeq {
  Deserializer& _des;
  usize _count{0};
  bool _finished{false};

 public:
  auto next_entry() -> Result<>;

  template <class T>
  auto for_each(auto&& f) && -> Result<> {
    while (!_finished) {
      _TRY(this->next_entry());
      if (!_finished) {
        auto val = _TRY(Deserialize<T>::deserialize(_des));
        f(mem::move(val));
      }
    }
    return Ok{};
  }
};

struct Deserializer::DeserializeMap {
  Deserializer& _des;
  usize _count{0};
  bool _finished{false};

 public:
  auto next_key() -> Result<Str>;

  template <class T>
  auto next_val() -> Result<T> {
    return Deserialize<T>::deserialize(_des);
  }

  template <class T>
  auto for_each(auto&& f) && -> Result<> {
    while (!_finished) {
      const auto key = _TRY(this->next_key());
      if (!_finished) {
        auto val = _TRY(this->template next_val<T>());
        f(key, mem::move(val));
      }
    }
    return Ok{};
  }
};

struct Deserializer::DeserializeObj {
  Deserializer& _des;
  usize _count{0};
  bool _finished{false};

 public:
  auto next_key() -> Result<Str>;

  template <class T>
  auto next_val() -> Result<T> {
    return Deserialize<T>::deserialize(_des);
  }

  auto for_each(auto&& f) && -> Result<> {
    while (!_finished) {
      const auto key = _TRY(this->next_key());
      if (!_finished) {
        f(key, _des);
      }
    }
    return Ok{};
  }
};

void to_writer(auto& writer, const auto& val) {
  auto ser = Serializer{writer};
  Serialize{val}.serialize(ser);
}

auto to_string(const auto& val) -> String {
  auto buf = String::new_();

  auto ser = Serializer{buf};
  Serialize{val}.serialize(ser);
  return mem::move(buf);
}

}  // namespace sfc::serde::json
