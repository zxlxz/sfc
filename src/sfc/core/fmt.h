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
};

struct Debug {
  static void fmt(bool self, Formatter& f);

  static void fmt(char self, Formatter& f);
  static void fmt(char16_t self, Formatter& f);
  static void fmt(char32_t self, Formatter& f);

  static void fmt(unsigned char self, Formatter& f);
  static void fmt(signed char self, Formatter& f);

  static void fmt(short self, Formatter& f);
  static void fmt(unsigned short self, Formatter& f);

  static void fmt(int self, Formatter& f);
  static void fmt(unsigned int self, Formatter& f);

  static void fmt(long self, Formatter& f);
  static void fmt(unsigned long self, Formatter& f);

  static void fmt(unsigned long long self, Formatter& f);
  static void fmt(long long self, Formatter& f);

  static void fmt(float self, Formatter& f);
  static void fmt(double self, Formatter& f);

  static void fmt(nullptr_t self, Formatter& f);
  static void fmt(const void* self, Formatter& f);
  static void fmt(const char* self, Formatter& f);

  template <trait::enum_ Self>
  static void fmt(const Self self, auto& f) {
    using I = __underlying_type(Self);
    if constexpr (requires { to_str(self); }) {
      f.write_str(to_str(self));
    } else {
      f.write_fmt({"{}({})", reflect::type_name<Self>(), I(self)});
    }
  }

  template <class T, usize N>
  static void fmt(const T (&v)[N], auto& f) {
    if constexpr (trait::same_<T, char>) {
      f.pad(Str{v, N});
    } else {
      Slice{v}.fmt(f);
    }
  }
};

template <class T>
void Display::fmt(const T& _self, auto& f) {
  if constexpr (trait::class_<T>) {
    _self.fmt(f);
  } else {
    Debug::fmt(_self, f);
  }
}

class Formatter {
  Write _out;
  Spec _spec = {};
  u16 _depth = 0;

 public:
  explicit Formatter(auto& out) : _out{out} {}
  Formatter(const Formatter&) = delete;

 public:
  auto spec() const -> Spec;
  void set_spec(Spec spec);

  auto type() const -> char;
  auto width() const -> Option<u32>;
  auto precision() const -> Option<u32>;
  auto depth() const -> u32;

 public:
  void write_str(Str s);
  void write_char(char c);
  void write_pad(char c, usize n);
  void write_fmt(const Args& args);

  void pad(Str s);
  void pad_num(bool is_neg, Str num_str);

 public:
  struct Block;

  struct DebugList;
  auto debug_list() -> DebugList;

  struct DebugSet;
  auto debug_set() -> DebugSet;

  struct DebugMap;
  auto debug_map() -> DebugMap;

  struct DebugTuple;
  auto debug_tuple(Str name) -> DebugTuple;

  struct DebugStruct;
  auto debug_struct(Str name) -> DebugStruct;
};

struct Formatter::Block {
  Formatter& _fmt;
  u32 _fields = 0;

 public:
  void entry(Str open);
  void finish(Str open, Str end);
  void indent();
};

struct Formatter::DebugList {
  Block _blk;

 public:
  auto entry(const auto& value) -> DebugList& {
    _blk.entry("[");
    Display::fmt(value, _blk._fmt);
    return *this;
  }

  auto entries(auto&& iter) -> DebugList& {
    iter.for_each([&](auto&& val) { this->entry(val); });
    return *this;
  }

  void finish() {
    _blk.finish("[", "]");
  }
};

struct Formatter::DebugTuple {
  Formatter::Block _blk;

 public:
  auto field(const auto& value) -> DebugTuple& {
    _blk.entry("(");
    Display::fmt(value, _blk._fmt);
    return *this;
  }

  void finish() {
    _blk.finish("(", ")");
  }
};

struct Formatter::DebugSet {
  Formatter::Block _blk;

 public:
  auto entry(const auto& value) -> DebugSet& {
    _blk.entry("{");
    Display::fmt(value, _blk._fmt);
    return *this;
  }

  auto entries(auto&& iter) -> DebugSet& {
    iter.for_each([&](auto&& val) { this->entry(val); });
    return *this;
  }

  void finish() {
    _blk.finish("{", "}");
  }
};

struct Formatter::DebugMap {
  Formatter::Block _blk;

 public:
  void key(Str key);

  void value(const auto& val) {
    Display::fmt(val, _blk._fmt);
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

  void finish() {
    _blk.finish("{", "}");
  }
};

struct Formatter::DebugStruct {
  Formatter::Block _blk;

 public:
  void key(Str key);

  void value(const auto& value) {
    Display::fmt(value, _blk._fmt);
  }

  auto field(Str key, const auto& value) -> DebugStruct& {
    this->key(key);
    this->value(value);
    return *this;
  }

  void finish() {
    _blk.finish("{", "}");
  }
};

Args::Args(const Fmts& fmts, const auto&... args) : _fmts{fmts}, _args{&args...} {
  static_assert(sizeof...(args) <= kMaxLen, "fmt::Args: too many arguments, should(<= 16)");
  if constexpr (sizeof...(args) > 0) {
    [[maybe_unused]] const auto f = []<class Self>(const Self&) -> Func {
      return [](const void* p, Formatter& f) { Display::fmt(*(Self*)p, f); };
    };
    static const Func kFuncList[] = {f(args)...};
    _func = kFuncList;
  }
}

// macro: write!(out, arg...)
void write(auto& out, const fmt::Fmts& fmts, const auto&... args) {
  if constexpr (requires { out.write_fmt({fmts, args...}); }) {
    out.write_fmt({fmts, args...});
  } else {
    Formatter{out}.write_fmt({fmts, args...});
  }
}

void writeln(auto& out, const fmt::Fmts& fmts, const auto&... args) {
  fmt::write(out, fmts, args...);
  out.write_str("\n");
}

}  // namespace sfc::fmt
