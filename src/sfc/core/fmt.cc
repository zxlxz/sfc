#include "sfc/core/fmt.h"

namespace sfc::fmt {

void Write::write_str(Str s) {
  _vtbl.write_str(ptr, s);
}

auto Formatter::type() const -> char {
  return _spec._type;
}

auto Formatter::width() const -> Option<u32> {
  if (!_spec._width) return {};
  return _spec._width;
}

auto Formatter::precision() const -> Option<u32> {
  if (!_spec._point) return {};
  return _spec._precision;
}

auto Formatter::depth() const -> u32 {
  return _depth;
}

void Formatter::write_str(Str s) {
  if (s._len == 0) return;
  _out.write_str(s);
}

void Formatter::write_char(char c) {
  _out.write_str({&c, 1});
}

void Formatter::write_pad(char c, usize n) {
  constexpr u32 BUF_LEN = 16;
  char buf[BUF_LEN] = {c, c, c, c, c, c, c, c, c, c, c, c, c, c, c, c};

  for (auto rem = n; rem > 0;) {
    const auto chunk = rem < BUF_LEN ? rem : BUF_LEN;
    this->write_str({buf, chunk});
    rem -= chunk;
  }
}

void Formatter::pad(Str s) {
  const auto pad_len = _spec._width < s._len ? 0 : _spec._width - s._len;
  const auto pad_chr = _spec.fill();

  switch (_spec._align) {
    default:
    case '<':
      this->write_str(s);
      this->write_pad(pad_chr, pad_len);
      break;
    case '>':
      this->write_pad(pad_chr, pad_len);
      this->write_str(s);
      break;
    case '=':
    case '^':
      this->write_pad(pad_chr, (pad_len + 0) / 2);
      this->write_str(s);
      this->write_pad(pad_chr, (pad_len + 1) / 2);
      break;
  }
}

void Formatter::pad_num(bool is_neg, Str body) {
  const auto pad_len = _spec._width < body._len ? 0 : _spec._width - body._len;
  const auto pad_chr = _spec.fill(_spec._alt ? '0' : ' ');

  const auto sign = _spec.sign(is_neg);
  const auto prefix = _spec.prefix();
  const auto align = _spec.align(pad_chr == '0' ? '=' : '>');

  switch (align) {
    default:
    case '>':
      this->write_pad(pad_chr, pad_len);
      this->write_str(sign);
      this->write_str(prefix);
      this->write_str(body);
      break;
    case '<':
      this->write_str(sign);
      this->write_str(prefix);
      this->write_str(body);
      this->write_pad(pad_chr, pad_len);
      break;
    case '=':
      this->write_str(sign);
      this->write_str(prefix);
      this->write_pad(pad_chr, pad_len);
      this->write_str(body);
      break;
    case '^':
      this->write_pad(pad_chr, (pad_len + 0) / 2);
      this->write_str(sign);
      this->write_str(prefix);
      this->write_str(body);
      this->write_pad(pad_chr, (pad_len + 1) / 2);
  }
}

auto Formatter::debug_list() -> DebugList {
  return DebugList{*this};
}

auto Formatter::debug_set() -> DebugSet {
  return DebugSet{*this};
}

auto Formatter::debug_map() -> DebugMap {
  return DebugMap{*this};
}

auto Formatter::debug_tuple(Str name) -> DebugTuple {
  this->write_str(name);
  return DebugTuple{*this};
}

auto Formatter::debug_struct(Str name) -> DebugStruct {
  this->write_str(name);
  return DebugStruct{*this};
}

void Formatter::Block::entry(Str begin) {
  const auto is_pretty = _fmt._spec._alt == '#';

  if (_fields == 0) {
    _fmt.write_str(begin);

    if (is_pretty) {
      _fmt._depth += 1;
    }
  }

  if (is_pretty) {
    if (_fields == 0) {
      _fmt.write_str("\n");
    } else {
      _fmt.write_str(",\n");
    }
    this->indent();
  } else {
    if (_fields != 0) {
      _fmt.write_str(", ");
    }
  }

  _fields += 1;
}

void Formatter::Block::indent() {
  constexpr u32 kTabSize = 2U;

  const auto space_count = _fmt._depth * kTabSize;
  _fmt.write_pad(' ', space_count);
}

void Formatter::Block::finish(Str begin, Str end) {
  const auto is_pretty = _fmt._spec._alt == '#';
  const auto has_fields = _fields > 0;

  if (has_fields) {
    if (is_pretty) {
      _fmt._depth -= 1;
      _fmt.write_str("\n");
      this->indent();
    }
  } else {
    _fmt.write_str(begin);
  }

  _fmt.write_str(end);
}

void Formatter::DebugMap::key(Str key) {
  _blk.entry("{");
  _blk._fmt.write_str("\"");
  _blk._fmt.write_str(key);
  _blk._fmt.write_str("\": ");
}

void Formatter::DebugStruct::key(Str key) {
  _blk.entry("{");
  _blk._fmt.write_str(key);
  _blk._fmt.write_str(": ");
}

void Formatter::write_fmt(const Args& args) {
  for (u32 i = 0; i < args._fmts._len; ++i) {
    const auto [fill, spec] = args._fmts._vals[i];
    this->write_str({fill._ptr, fill._len});

    const auto xarg = args._args[i];
    const auto xfmt = args._func[i];
    const auto old_spec = this->_spec;
    this->_spec = spec;
    xfmt(xarg, *this);
    this->_spec = old_spec;
  }

  const auto tail = args._fmts._tail;
  this->write_str({tail._ptr, tail._len});
}

}  // namespace sfc::fmt
