#pragma once

#include "sfc/core/cmp.h"
#include "sfc/core/num.h"
#include "sfc/core/tuple.h"

namespace sfc::fmt {

class Formatter;

struct Display {
  static void fmt(const auto& self, auto& f);
};

struct Spec {
  char _fill = 0;
  char _align = 0;  // [<>^=]
  char _sign = 0;   // [+- ]
  char _alt = 0;    // [#]
  char _point = 0;  // [.]
  char _type = 0;   // [*]

  u8 _width = 0;      // max width=255
  u8 _precision = 0;  // max precision is 255

 public:
  auto type(char default_type = 0) const -> char {
    return _type ? _type : default_type;
  }

  auto align(char default_align = 0) const -> char {
    return _align ? _align : default_align;
  }

  auto fill(char default_type = ' ') const -> char {
    return _fill ? _fill : default_type;
  }

  auto width() const -> u32 {
    return _width;
  }

  auto precision(u32 default_prec = 0) const -> u32 {
    return _point ? _precision : default_prec;
  }

  auto sign(bool is_neg) const -> str::Str;
  auto prefix() const -> str::Str;

 public:
  struct Parser {
    const char* _ptr;
    const char* _end;

   public:
    constexpr auto pop() -> char {
      if (_ptr >= _end) return 0;
      return *_ptr++;
    }

    constexpr auto pop_if(auto... c) -> char {
      const auto t = _ptr < _end ? *_ptr : 0;
      if (!((t == c) || ...)) return 0;
      return *_ptr++;
    }

    template <class T = u32>
    constexpr auto extract_uint() -> T {
      auto res = u64{0};
      for (; _ptr < _end; ++_ptr) {
        const auto c = *_ptr;
        if (!(c >= '0' && c <= '9')) break;
        res = res * 10 + u32(c - '0');
      }
      return T(cmp::min(res, num::Int<T>::MAX));
    }
  };

  // [[fill]align][sign][#][0][width][.precision][type]
  consteval static auto from_str(auto s) noexcept -> Spec {
    if (s._len == 0) {
      return {};
    }

    auto p = Parser{s._ptr, s._ptr + s._len};
    p.pop_if(':');

    auto res = Spec{};
    res._fill = p.pop();
    res._align = p.pop_if('<', '>', '=', '^');
    if (res._fill && !res._align) {
      p._ptr -= 1;
      res._fill = 0;
      res._align = p.pop_if('<', '>', '=', '^');
    }

    res._sign = p.pop_if('+', '-');
    res._alt = p.pop_if('#');
    if (!res._fill) {
      res._fill = p.pop_if('0');
    }

    res._width = p.extract_uint<u8>();
    if (char ch = p.pop_if('.')) {
      res._point = ch;
      res._precision = p.extract_uint<u8>();
    }
    res._type = p.pop();
    return res;
  }
};

struct Fmts {
  static constexpr auto kMaxLen = 16U;
  struct Fill {
    const char* _ptr = nullptr;
    usize _len = 0;
  };

  struct Item {
    Fill _fill = {};
    Spec _spec = {};
  };

  usize _len = 0;
  Item _vals[kMaxLen] = {};
  Fill _tail = {};

 public:
  consteval Fmts(const char* s) noexcept {
#if !defined(__INTELLISENSE__) && !defined(__clang_analyzer__)
    auto read_to = [&](const char* p, char c) {
      while (*p && *p != c) {
        p++;
      }
      return p;
    };

    auto p = s;
    for (_len = 0U; _len < kMaxLen; ++_len) {
      const auto a = read_to(p, '{');
      const auto b = read_to(a, '}');
      if (*a != '{' || *b != '}') break;
      _vals[_len] = {Fill{p, usize(a - p)}, Spec::from_str(Fill{a + 1, usize(b - a) - 1})};
      p = b + 1;
    }
    _tail = Fill{p, __builtin_strlen(p)};
#endif
  }
};

struct Args {
  static constexpr u32 kMaxLen = 16U;
  using Func = void (*)(const void* self, Formatter& fmt);

  const Fmts& _fmts;
  const Func* _func;
  const void* _args[kMaxLen] = {};

 public:
  Args(const Fmts& fmts, const auto&... args);
  Args(const Args&) = delete;

 public:
  void fmt(auto& f) const {
    f.write_fmt(*this);
  }
};

}  // namespace sfc::fmt
