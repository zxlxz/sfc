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

    auto string_len = [&] -> usize {
      if (_buf.len() < 2) {
        return 0;
      }

      auto prev_escape = false;
      for (auto idx = 1U; idx < _buf._len; ++idx) {
        const auto c = _buf[idx];
        if (c == '"' && !prev_escape) {
          return idx + 1;
        }
        prev_escape = (c == '\\') ? !prev_escape : false;
      }
      return 0;
    };

    auto number_len = [&] -> usize {
      for (auto idx = 1U; idx < _buf._len; ++idx) {
        const auto c = _buf[idx];
        const auto is_num = ('0' <= c && c <= '9') || c == '+' || c == '-' || c == '.' || c == 'e' || c == 'E';
        if (!is_num) {
          return idx;
        }
      }
      return _buf._len;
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
        if (!_buf.starts_with("null")) {
          return Error::InvalidToken;
        }
        return read(sizeof("null") - 1);
      }
      case 't': {
        if (!_buf.starts_with("true")) {
          return Error::InvalidToken;
        }
        return read(sizeof("true") - 1);
      }
      case 'f': {
        if (!_buf.starts_with("false")) {
          return Error::InvalidToken;
        }
        return read(sizeof("false") - 1);
      }
      case '"': {
        const auto len = string_len();
        if (len == 0) {
          return Error::InvalidString;
        }
        return read(len);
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
        const auto len = number_len();
        if (len == 0) {
          return Error::InvalidNumber;
        }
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

    if (tok == Token::True) {
      _TRY(this->read_tok(Token::True));
      return true;
    } else if (tok == Token::False) {
      _TRY(this->read_tok(Token::False));
      return false;
    } else {
      return Error::ExpectedBool;
    }
  }

  auto read_num() -> Result<Str> {
    return this->read_tok(Token::Number);
  }

  auto read_str() -> Result<Str> {
    const auto str_val = _TRY(this->read_tok(Token::String));
    if (str_val._len < 2) {
      return Error::InvalidString;
    }
    return str_val[{1, str_val._len - 1}];
  }
};

struct JsonWriter {
  fmt::Write& _out;

 public:
  void write_null() {
    _out.write_str("null");
  }

  void write_bool(bool val) {
    if (val) {
      _out.write_str("true");
    } else {
      _out.write_str("false");
    }
  }

  void write_int(auto val) {
    fmt::write(_out, "{}", val);
  }

  void write_flt(auto val) {
    fmt::write(_out, "{}", val);
  }

  void write_str(Str val) {
    fmt::write(_out, "\"{}\"", val);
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

    _out.write_str("\"");
    _out.write_str(key);
    _out.write_str("\": ");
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

void Serializer::SerializeSeq::finish() {
  if (_count == 0) {
    _ser._out.write_str("[]");
  } else {
    _ser._out.write_str("]");
  }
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

  const auto num_str = _TRY(imp.read_num());
  const auto num_res = num_str.parse<T>().ok_or(Error::InvalidNumber);
  return num_res;
}

template <class T>
auto Deserializer::deserialize_flt() -> Result<T> {
  auto imp = JsonReader{_buf};

  const auto num_str = _TRY(imp.read_num());
  const auto num_res = num_str.parse<T>().ok_or(Error::InvalidNumber);
  return num_res;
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
