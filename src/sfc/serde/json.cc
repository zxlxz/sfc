#include "sfc/serde/json.h"

namespace sfc::serde::json {

namespace {

enum class Token {
  Comma,        // ','
  Colon,        // ':'
  Null,         // 'null'
  True,         // 'true'
  False,        // 'false'
  String,       // string ".*"
  Number,       // number [0-9*]
  ArrayBegin,   // '['
  ArrayEnd,     // ']'
  ObjectBegin,  // '{'
  ObjectEnd,    // '}'
  Other,        // other
};

template <usize N>
struct SBuf {
  char _buf[N];
  usize _len = 0;

 public:
  auto as_str() const -> Str {
    return Str{_buf, _len};
  }

  void set_len(usize len) {
    _len = len;
  }

  void write_str(Str s) {
    const auto n = cmp::min(s._len, N - _len);
    ptr::copy_nonoverlapping(s._ptr, _buf + _len, n);
    _len += n;
  }

  void write_val(auto val) {
    auto fmter = fmt::Formatter{*this};
    fmt::Display::fmt(val, fmter);
  }
};

struct JsonReader {
  Str& _buf;

 public:
  auto peek_tok() -> Result<Token> {
    _buf = _buf.trim_start();
    if (_buf.is_empty()) {
      return Error::UnexpectedEof;
    }

    const auto ch = _buf[0];
    switch (ch) {
      case ',': return Token::Comma;
      case ':': return Token::Colon;
      case '[': return Token::ArrayBegin;
      case ']': return Token::ArrayEnd;
      case '{': return Token::ObjectBegin;
      case '}': return Token::ObjectEnd;
      case '"': return Token::String;
      case '+':
      case '-':
      case '.':
      case '0':
      case '1':
      case '2':
      case '3':
      case '4':
      case '5':
      case '6':
      case '7':
      case '8':
      case '9': return Token::Number;
      case 'n': return Token::Null;
      case 't': return Token::True;
      case 'f': return Token::False;
      default:  return Error::InvalidToken;
    }
  }

  auto next_tok() -> Result<Str> {
    if (_buf.is_empty()) {
      return Error::UnexpectedEof;
    }

    auto read = [&](usize n) -> Result<Str> {
      if (_buf.len() < n) {
        return Error::UnexpectedEof;
      }
      const auto [a, b] = _buf.split_at(n);
      _buf = b;
      return a;
    };

    auto keyword_end = [](char c) {
      return !(('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z') || ('0' <= c && c <= '9'));
    };

    auto number_end = [](char c) {
      return !(('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z') || ('0' <= c && c <= '9') ||
               c == '+' || c == '-' || c == '.');
    };

    switch (_buf[0]) {
      default: {
        return Error::InvalidToken;
      }
      case '[':
      case ']':
      case '{':
      case '}':
      case ',':
      case ':': {
        return read(1);
      }
      case 'n': {
        const auto len = _buf.find(keyword_end).unwrap_or(_buf._len);
        if (_buf[{0, len}] != "null") {
          return Error::InvalidToken;
        }
        return read(len);
      }
      case 't': {
        const auto len = _buf.find(keyword_end).unwrap_or(_buf._len);
        if (_buf[{0, len}] != "true") {
          return Error::InvalidToken;
        }
        return read(len);
      }
      case 'f': {
        const auto len = _buf.find(keyword_end).unwrap_or(_buf._len);
        if (_buf[{0, len}] != "false") {
          return Error::InvalidToken;
        }
        return read(len);
      }
      case '"': {
        auto prev_escape = false;
        auto str_end = [&](char c) {
          if (c == '"' && !prev_escape) {
            return true;
          }
          prev_escape = (c == '\\') && !prev_escape;
          return false;
        };
        const auto end_pos = _TRY(_buf[{1, _buf._len}].find(str_end).ok_or(Error::InvalidString));
        return read(end_pos + 2);
      }
      case '+':
      case '-':
      case '.':
      case '0':
      case '1':
      case '2':
      case '3':
      case '4':
      case '5':
      case '6':
      case '7':
      case '8':
      case '9': {
        const auto len = _buf.find(number_end).unwrap_or(_buf._len);
        return read(len);
      }
    }
  }

  auto read_tok(Token expected) -> Result<Str> {
    const auto next_tok = _TRY(this->peek_tok());
    if (next_tok != expected) {
      switch (expected) {
        case Token::Comma:       return Error::ExpectedComma;
        case Token::Colon:       return Error::ExpectedColon;
        case Token::ArrayBegin:  return Error::ExpectedArrayBegin;
        case Token::ArrayEnd:    return Error::ExpectedArrayEnd;
        case Token::ObjectBegin: return Error::ExpectedObjectBegin;
        case Token::ObjectEnd:   return Error::ExpectedObjectEnd;
        case Token::Null:        return Error::ExpectedNull;
        case Token::Number:      return Error::ExpectedNumber;
        case Token::String:      return Error::ExpectedString;
        default:                 return Error::InvalidToken;
      }
    }

    return this->next_tok();
  }

  auto read_null() -> Result<> {
    _TRY(this->read_tok(Token::Null));
    return Ok{};
  }

  auto read_bool() -> Result<bool> {
    const auto tok = _TRY(this->peek_tok());
    switch (tok) {
      case Token::True: {
        _TRY(this->read_tok(Token::True));
        return true;
      }
      case Token::False: {
        _TRY(this->read_tok(Token::False));
        return false;
      }
      default: {
        return Error::ExpectedBool;
      }
    }
  }

  auto read_str() -> Result<Str> {
    const auto str_val = _TRY(this->read_tok(Token::String));
    if (str_val._len < 2) {
      return Error::InvalidString;
    }
    return str_val[{1, str_val._len - 1}];
  }

  template <class T>
  auto read_num() -> Result<T> {
    const auto num_str = _TRY(this->read_tok(Token::Number));
    return num_str.parse<T>().ok_or(Error::InvalidNumber);
  }
};

struct JsonWriter {
  fmt::Write& _out;

 public:
  void write_null() {
    _out.write_str("null");
  }

  void write_bool(bool val) {
    const auto str_val = val ? Str{"true"} : Str{"false"};
    _out.write_str(str_val);
  }

  void write_int(auto val) {
    auto buf = SBuf<32>{};
    buf.write_val(val);
    _out.write_str(buf.as_str());
  }

  void write_flt(auto val) {
    auto buf = SBuf<32>{};
    buf.write_val(val);
    _out.write_str(buf.as_str());
  }

  void write_str(Str val) {
    _out.write_str("\"");
    _out.write_str(val);
    _out.write_str("\"");
  }

  void write_seq_entry(usize cnt) {
    if (cnt == 0) {
      _out.write_str("[");
    } else {
      _out.write_str(", ");
    }
  }

  void write_seq_finish(usize cnt) {
    if (cnt == 0) {
      _out.write_str("[]");
    } else {
      _out.write_str("]");
    }
  }

  void write_object_entry(Str key, usize cnt) {
    if (cnt == 0) {
      _out.write_str("{");
    } else {
      _out.write_str(", ");
    }

    this->write_str(key);
    _out.write_str(": ");
  }

  void write_object_finish(usize cnt) {
    if (cnt == 0) {
      _out.write_str("{}");
    } else {
      _out.write_str("}");
    }
  }
};

}  // namespace

auto to_str(Error e) -> Str {
  switch (e) {
    case Error::Success:             return "Error::Success";
    case Error::InvalidToken:        return "Error::InvalidToken";
    case Error::UnexpectedEof:       return "Error::UnexpectedEof";
    case Error::ExpectedComma:       return "Error::ExpectedComma";
    case Error::ExpectedColon:       return "Error::ExpectedColon";
    case Error::ExpectedArrayBegin:  return "Error::ExpectedArrayBegin";
    case Error::ExpectedArrayEnd:    return "Error::ExpectedArrayEnd";
    case Error::ExpectedObjectBegin: return "Error::ExpectedObjectBegin";
    case Error::ExpectedObjectEnd:   return "Error::ExpectedObjectEnd";
    case Error::ExpectedNull:        return "Error::ExpectedNull";
    case Error::ExpectedBool:        return "Error::ExpectedBool";
    case Error::ExpectedNumber:      return "Error::ExpectedNumber";
    case Error::ExpectedString:      return "Error::ExpectedString";
    case Error::InvalidNumber:       return "Error::InvalidNumber";
    case Error::InvalidString:       return "Error::InvalidString";
  }
  return "Error::Unknown";
}

void Serializer::serialize_null() {
  auto imp = JsonWriter{_out};
  imp.write_null();
}

void Serializer::serialize_bool(bool val) {
  auto imp = JsonWriter{_out};
  imp.write_bool(val);
}

void Serializer::serialize_int(auto val) {
  auto imp = JsonWriter{_out};
  imp.write_int(val);
}

void Serializer::serialize_flt(auto val) {
  auto imp = JsonWriter{_out};
  imp.write_flt(val);
}

void Serializer::serialize_str(Str val) {
  auto imp = JsonWriter{_out};
  imp.write_str(val);
}

auto Serializer::serialize_seq() -> SerializeSeq {
  return SerializeSeq{*this};
}

auto Serializer::serialize_obj() -> SerializeObj {
  return SerializeObj{*this};
}

auto Serializer::serialize_map() -> SerializeObj {
  return SerializeObj{*this};
}

void Serializer::SerializeSeq::finish() {
  auto imp = JsonWriter{_ser._out};
  imp.write_seq_finish(_count);
}

void Serializer::SerializeSeq::serialize_imp() {
  auto imp = JsonWriter{_ser._out};
  imp.write_seq_entry(_count++);
}

void Serializer::SerializeObj::serialize_key(Str key) {
  auto imp = JsonWriter{_ser._out};
  imp.write_object_entry(key, _count++);
}

void Serializer::SerializeObj::finish() {
  auto imp = JsonWriter{_ser._out};
  imp.write_object_finish(_count);
}

auto Deserializer::deserialize_null() -> Result<> {
  auto imp = JsonReader{_buf};
  return imp.read_null();
}

auto Deserializer::deserialize_bool() -> Result<bool> {
  auto imp = JsonReader{_buf};
  return imp.read_bool();
}

template <class T>
auto Deserializer::deserialize_int() -> Result<T> {
  auto imp = JsonReader{_buf};
  return imp.template read_num<T>();
}

template <class T>
auto Deserializer::deserialize_flt() -> Result<T> {
  auto imp = JsonReader{_buf};
  return imp.template read_num<T>();
}

auto Deserializer::deserialize_str() -> Result<Str> {
  auto imp = JsonReader{_buf};
  return imp.read_str();
}

auto Deserializer::as_seq() -> DeserializeSeq {
  return DeserializeSeq{*this};
}

auto Deserializer::DeserializeSeq::next_entry() -> Result<> {
  if (_finished) {
    return Ok{};
  }

  auto parser = JsonReader{_des._buf};

  // '['
  if (_count == 0) {
    _TRY(parser.read_tok(Token::ArrayBegin));
  }

  // ']'
  {
    const auto tok_end = _TRY(parser.peek_tok());
    if (tok_end == Token::ArrayEnd) {
      _TRY(parser.next_tok());
      _finished = true;
      return Ok{};
    }
  }

  // ','
  if (_count != 0) {
    _TRY(parser.read_tok(Token::Comma));
  }

  _count += 1;
  return Ok{};
}

auto Deserializer::as_map() -> DeserializeMap {
  return DeserializeMap{*this};
}

auto Deserializer::DeserializeMap::next_key() -> Result<Str> {
  if (_finished) {
    return Str{};
  }

  auto imp = JsonReader{_des._buf};

  // '{'
  if (_count == 0) {
    _TRY(imp.read_tok(Token::ObjectBegin));
  }

  // '}'
  {
    const auto tok_end = _TRY(imp.peek_tok());
    if (tok_end == Token::ObjectEnd) {
      _TRY(imp.next_tok());
      _finished = true;
      return Str{};
    }
  }

  // ','
  if (_count != 0) {
    _TRY(imp.read_tok(Token::Comma));
  }

  const auto key = imp.read_str();
  _TRY(imp.read_tok(Token::Colon));
  _count += 1;

  return key;
}

auto Deserializer::as_obj() -> DeserializeObj {
  return DeserializeObj{*this};
}

auto Deserializer::DeserializeObj::next_key() -> Result<Str> {
  if (_finished) {
    return Str{};
  }

  auto imp = JsonReader{_des._buf};

  // '{'
  if (_count == 0) {
    _TRY(imp.read_tok(Token::ObjectBegin));
  }

  // '}'
  {
    const auto tok_end = _TRY(imp.peek_tok());
    if (tok_end == Token::ObjectEnd) {
      _TRY(imp.next_tok());
      _finished = true;
      return Str{};
    }
  }

  // ','
  if (_count != 0) {
    _TRY(imp.read_tok(Token::Comma));
  }

  const auto key = _TRY(imp.read_str());
  _TRY(imp.read_tok(Token::Colon));

  _count += 1;
  return key;
}

#define SFC_IMPL_INT(T)                                              \
  template void Serializer::serialize_int(signed T);                 \
  template void Serializer::serialize_int(unsigned T);               \
  template auto Deserializer::deserialize_int() -> Result<signed T>; \
  template auto Deserializer::deserialize_int() -> Result<unsigned T>

SFC_IMPL_INT(char);
SFC_IMPL_INT(short);
SFC_IMPL_INT(int);
SFC_IMPL_INT(long);
SFC_IMPL_INT(long long);
#undef SFC_IMPL_INT

template void Serializer::serialize_flt(float);
template void Serializer::serialize_flt(double);

template auto Deserializer::deserialize_flt() -> Result<float>;
template auto Deserializer::deserialize_flt() -> Result<double>;

}  // namespace sfc::serde::json
