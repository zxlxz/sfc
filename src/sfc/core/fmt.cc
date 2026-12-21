#include "sfc/core/fmt.h"

namespace sfc::fmt {

void Write::write_str(Str s) {
  _vtbl.write_str(ptr, s);
}

void Write::write_chr(char c, usize cnt) {
  const char buf[] = {c, c, c, c, c, c, c, c, c, c, c, c, c, c, c, c};

  for (auto rem = cnt; rem > 0;) {
    const auto chunk = rem < sizeof(buf) ? rem : sizeof(buf);
    this->write_str({buf, chunk});
    rem -= chunk;
  }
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

void Formatter::pad(Str s) {
  const auto pad_len = _spec._width < s._len ? 0 : _spec._width - s._len;
  const auto pad_chr = _spec.fill();

  switch (_spec._align) {
    default:
    case '<':
      _out.write_str(s);
      _out.write_chr(pad_chr, pad_len);
      break;
    case '>':
      _out.write_chr(pad_chr, pad_len);
      _out.write_str(s);
      break;
    case '=':
    case '^':
      _out.write_chr(pad_chr, (pad_len + 0) / 2);
      _out.write_str(s);
      _out.write_chr(pad_chr, (pad_len + 1) / 2);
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
      _out.write_chr(pad_chr, pad_len);
      _out.write_str(sign);
      _out.write_str(prefix);
      _out.write_str(body);
      break;
    case '<':
      _out.write_str(sign);
      _out.write_str(prefix);
      _out.write_str(body);
      _out.write_chr(pad_chr, pad_len);
      break;
    case '=':
      _out.write_str(sign);
      _out.write_str(prefix);
      _out.write_chr(pad_chr, pad_len);
      _out.write_str(body);
      break;
    case '^':
      _out.write_chr(pad_chr, (pad_len + 0) / 2);
      _out.write_str(sign);
      _out.write_str(prefix);
      _out.write_str(body);
      _out.write_chr(pad_chr, (pad_len + 1) / 2);
  }
}

auto Formatter::debug_list(Option<bool> pretty) -> DebugList {
  const auto is_pretty = auto{pretty}.unwrap_or(_spec._alt == '#');
  return DebugList{*this, is_pretty};
}

auto Formatter::debug_set(Option<bool> pretty) -> DebugSet {
  const auto is_pretty = auto{pretty}.unwrap_or(_spec._alt == '#');
  return DebugSet{*this, is_pretty};
}

auto Formatter::debug_map(Option<bool> pretty) -> DebugMap {
  const auto is_pretty = auto{pretty}.unwrap_or(_spec._alt == '#');
  return DebugMap{*this, is_pretty};
}

auto Formatter::debug_tuple(Str name, Option<bool> pretty) -> DebugTuple {
  const auto is_pretty = auto{pretty}.unwrap_or(_spec._alt == '#');

  this->write_str(name);
  return DebugTuple{*this, is_pretty};
}

auto Formatter::debug_struct(Str name, Option<bool> pretty) -> DebugStruct {
  const auto is_pretty = auto{pretty}.unwrap_or(_spec._alt == '#');

  this->write_str(name);
  return DebugStruct{*this, is_pretty};
}

struct BlockPair {
  Str _open;
  Str _close;

 public:
  template <class T>
  static auto for_value([[maybe_unused]] const T& blk) -> BlockPair {
    if constexpr (trait::any_<T, Formatter::DebugTuple>) return {"(", ")"};
    if constexpr (trait::any_<T, Formatter::DebugList, Formatter::DebugSet>) return {"[", "]"};
    if constexpr (trait::any_<T, Formatter::DebugMap, Formatter::DebugStruct>) return {"{", "}"};
    return {"", ""};
  }
};

void Formatter::Block::next(this auto& self) {
  const auto [s_open, _] = BlockPair::for_value(self);

  if (self._fields == 0) {
    self._fmt.write_str(s_open);

    if (self._pretty) {
      self._fmt._depth += 1;
    }
  }

  if (self._pretty) {
    if (self._fields == 0) {
      self._fmt.write_str("\n");
    } else {
      self._fmt.write_str(",\n");
    }
    self._fmt._out.write_chr(' ', self._fmt._depth * kTabSize);
  } else {
    if (self._fields != 0) {
      self._fmt.write_str(", ");
    }
  }

  self._fields += 1;
}

void Formatter::Block::finish(this auto& self) {
  const auto [open, close] = BlockPair::for_value(self);

  if (self._fields == 0) {
    self._fmt.write_str(open);
    self._fmt.write_str(close);
    return;
  }

  if (self._pretty) {
    self._fmt._depth -= 1;
    self._fmt.write_str(",\n");
    self._fmt._out.write_chr(' ', self._fmt._depth * kTabSize);
  }
  self._fmt.write_str(close);
}

template void Formatter::Block::next(this Formatter::DebugList& self);
template void Formatter::Block::next(this Formatter::DebugSet& self);
template void Formatter::Block::next(this Formatter::DebugMap& self);
template void Formatter::Block::next(this Formatter::DebugTuple& self);
template void Formatter::Block::next(this Formatter::DebugStruct& self);

template void Formatter::Block::finish(this Formatter::DebugList& self);
template void Formatter::Block::finish(this Formatter::DebugSet& self);
template void Formatter::Block::finish(this Formatter::DebugMap& self);
template void Formatter::Block::finish(this Formatter::DebugTuple& self);
template void Formatter::Block::finish(this Formatter::DebugStruct& self);

void Formatter::DebugMap::key(Str key) {
  this->next();
  _fmt.write_str("\"");
  _fmt.write_str(key);
  _fmt.write_str("\": ");
}

void Formatter::DebugStruct::key(Str key) {
  this->next();
  _fmt.write_str(key);
  _fmt.write_str(": ");
}

void Formatter::write_fmt(const Args& args) {
  struct XArg {
    Spec _spec;
    const void* _val;
    void (*_fmt)(const void*, Formatter&);

    void fmt(Formatter& f) const {
      if (_val == nullptr) return;
      const auto old_spec = f._spec;
      f._spec = _spec;
      _fmt(_val, f);
      f._spec = old_spec;
    }
  };

  const auto pats = Str{args._fmts._str, args._fmts._str_len};
  const auto segs = Slice{args._fmts._segs, args._fmts._seg_cnt};
  const auto vals = Slice{args._args, args._fmts._seg_cnt};
  const auto fmts = Slice{args._func, args._fmts._seg_cnt};

  auto get_fill = [&](u32 idx) -> Str {
    const auto start = idx == 0 ? 0U : segs[idx - 1].end + 1;
    const auto end = idx == segs._len ? pats._len : segs[idx].start;
    return Str{pats._ptr + start, end - start};
  };

  for (u32 i = 0; i < segs._len; ++i) {
    const auto fill = get_fill(i);
    this->write_str(fill);

    const auto xarg = XArg{segs[i].spec, vals[i], fmts[i]};
    xarg.fmt(*this);
  }

  const auto last_fill = get_fill(segs._len);
  this->write_str(last_fill);
}

}  // namespace sfc::fmt
