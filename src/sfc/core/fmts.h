#pragma once

#include "sfc/core/num.h"

namespace sfc::fmt {

struct Formatter;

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
      return _ptr < _end ? *_ptr++ : char(0);
    }

    constexpr auto pop_if(auto... c) -> char {
      const auto t = _ptr < _end ? *_ptr : 0;
      if (!((t == c) || ...)) return 0;
      return *_ptr++;
    }

    template <class T>
    constexpr auto extract_uint() -> T {
      auto res = u64{0};
      for (; _ptr < _end; ++_ptr) {
        const auto c = *_ptr;
        if (!(c >= '0' && c <= '9')) break;
        res = res * 10 + u32(c - '0');
        if (res > num::max_value<T>()) throw "fmt::Spec::parse: integer too large";
      }
      return T(res);
    }
  };

  // [[fill]align][sign][#][0][width][.precision][type]
  constexpr static auto from_str(const char* begin, const char* end) -> Spec {
    if (begin == end) return {};

    auto p = Parser{begin, end};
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
  struct Segment {
    u32 start;  // match '{'
    u32 end;    // match '}'
    Spec spec;
  };

  const char* _str = nullptr;
  u32 _str_len = 0;
  u32 _seg_cnt = 0;
  Segment _segs[kMaxLen] = {};

 public:
  consteval Fmts(const char* s) : _str{s}, _str_len{u32(__builtin_strlen(s))} {
#if !defined(__INTELLISENSE__) && !defined(__clang_analyzer__)
    const auto end = s + _str_len;
    auto read_to = [end](const char* p, char c) {
      while (p != end && *p != c) {
        ++p;
      }
      return p;
    };
    auto p = s;
    for (; _seg_cnt < kMaxLen; ++_seg_cnt) {
      const auto a = read_to(p, '{');
      const auto b = read_to(a, '}');
      if (b == end) break;
      _segs[_seg_cnt] = {u32(a - s), u32(b - s), Spec::from_str(a + 1, b)};
      p = b + 1;
    }
#endif
  }

  Fmts(const Fmts&) = delete;
};

struct Args {
  static constexpr u32 kMaxLen = 16U;
  using Func = void (*)(const void* self, Formatter& fmt);
  const Fmts& _fmts;
  const Func* _func = nullptr;
  const void* _args[kMaxLen] = {};

 public:
  Args(const Fmts& fmts, const auto&... args);

 public:
  void fmt(auto& f) const {
    f.write_fmt(*this);
  }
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
};

struct Display {
  static void fmt(const auto& self, auto& f) {
    Debug::fmt(self, f);
  }

  static void fmt(const trait::class_ auto& self, auto& f) {
    self.fmt(f);
  }

  static void fmt(const trait::enum_ auto& self, auto& f) {
    f.write_str(to_str(self));
  }

  template <class T, usize N>
  static void fmt(const T (&v)[N], auto& f) {
    auto imp = f.debug_list(false);
    for (auto& item : v) {
      imp.entry(item);
    }
    imp.finish();
  }

  template <usize N>
  static void fmt(const char (&v)[N], auto& f) {
    f.pad(v);
  }
};

}  // namespace sfc::fmt
