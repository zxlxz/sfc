#pragma once

#include "sfc/core/str.h"
#include "sfc/core/fmts.h"
#include "sfc/core/trait.h"
#include "sfc/core/reflect.h"

namespace sfc::fmt {

class Write {
  struct VTbl {
    void (*write_str)(void*, Str);
  };

  template <class X>
  static constexpr auto sVTBL = VTbl{
      .write_str = [](void* x, Str s) { (void)((X*)x)->write_str(s); },
  };

  void* ptr;
  const VTbl& _vtbl;

 public:
  template <trait::not_<Write> X>
  Write(X& x) : ptr{&x}, _vtbl{sVTBL<X>} {}

 public:
  void write_str(Str s);
  void write_chr(char c, usize n);
};

struct Formatter {
  Write _out;
  Spec _spec = {};
  u32 _depth = 0;

 public:
  auto type() const -> char;
  auto width() const -> Option<u32>;
  auto precision() const -> Option<u32>;
  auto depth() const -> u32;

 public:
  void write_str(Str s);
  void write_char(char c);
  void write_fmt(const Args& args);

  void pad(Str s);
  void pad_num(bool is_neg, Str num_str);

 public:
  struct Block;

  struct DebugList;
  auto debug_list(Option<bool> pretty = {}) -> DebugList;

  struct DebugSet;
  auto debug_set(Option<bool> pretty = {}) -> DebugSet;

  struct DebugMap;
  auto debug_map(Option<bool> pretty = {}) -> DebugMap;

  struct DebugTuple;
  auto debug_tuple(Str name = {}, Option<bool> pretty = {}) -> DebugTuple;

  struct DebugStruct;
  auto debug_struct(Str name = {}, Option<bool> pretty = {}) -> DebugStruct;
};

struct Formatter::Block {
  static constexpr u32 kTabSize = 2U;
  Formatter& _fmt;
  bool _pretty = false;
  u32 _fields = 0;

 public:
  void next(this auto& self);
  void finish(this auto& self);
};

struct Formatter::DebugList : Block {
  auto entry(const auto& value) -> DebugList& {
    this->next();
    Display::fmt(value, this->_fmt);
    return *this;
  }

  auto entries(auto&& iter) -> DebugList& {
    iter.for_each([&](auto&& val) { this->entry(val); });
    return *this;
  }
};

struct Formatter::DebugTuple : Block {
  auto field(const auto& value) -> DebugTuple& {
    this->next();
    Display::fmt(value, this->_fmt);
    return *this;
  }

  auto fields(auto&& iter) -> DebugTuple& {
    iter.for_each([&](auto&& val) { this->field(val); });
    return *this;
  }
};

struct Formatter::DebugSet : Block {
  auto entry(const auto& value) -> DebugSet& {
    this->next();
    Display::fmt(value, this->_fmt);
    return *this;
  }

  auto entries(auto&& iter) -> DebugSet& {
    iter.for_each([&](auto&& val) { this->entry(val); });
    return *this;
  }
};

struct Formatter::DebugMap : Block {
  void key(Str key);

  void value(const auto& val) {
    Display::fmt(val, this->_fmt);
  }

  auto entry(Str key, const auto& value) -> DebugMap& {
    this->key(key);
    this->value(value);
    return *this;
  }

  auto entries(auto&& iter) -> DebugMap& {
    iter.for_each([&](const auto& item) {
      const auto& [k, v] = item;
      this->entry(k, v);
    });
    return *this;
  }
};

struct Formatter::DebugStruct : Block {
  void key(Str key);

  void value(const auto& value) {
    Display::fmt(value, this->_fmt);
  }

  auto field(Str key, const auto& value) -> DebugStruct& {
    this->key(key);
    this->value(value);
    return *this;
  }
};

template <class... U>
Args::Args(const Fmts<sizeof...(U)>& fmts, const U&... args)
    : _str{fmts._str}, _len{fmts._len}, _cnt{fmts._cnt}, _segs{fmts._segs}, _args{&args...} {
  static_assert(sizeof...(args) <= kMaxLen, "fmt::Args: too many arguments");

  if constexpr (sizeof...(args) > 0) {
    [[maybe_unused]] const auto f = []<class X>(const X&) -> Func {
      return [](const void* p, Formatter& f) { Display::fmt(*(const X*)p, f); };
    };
    static const Func kFuncList[] = {f(args)...};
    _func = kFuncList;
  }
}

// macro: write!(out, arg...)
template <class W, class... U>
void write(W& out, const Fmts<sizeof...(U)>& fmts, const U&... args) {
  if constexpr (requires { out.write_fmt({fmts, args...}); }) {
    out.write_fmt({fmts, args...});
  } else {
    Formatter{out}.write_fmt({fmts, args...});
  }
}

template <class W, class... U>
void writeln(W& out, const Fmts<sizeof...(U)>& fmts, const U&... args) {
  fmt::write(out, fmts, args...);
  out.write_str("\n");
}

}  // namespace sfc::fmt
