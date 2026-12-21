#pragma once

#include "sfc/core/fmts.h"

namespace sfc::panic {

struct SourceLoc {
  const char* func;
  const char* file;
  int line;

 public:
  static auto current(const char* func = __builtin_FUNCTION(),
                      const char* file = __builtin_FILE(),
                      int line = __builtin_LINE()) -> SourceLoc {
    return {func, file, line};
  }

 public:
  void fmt(fmt::Formatter& f) const;
};

struct PanicError {
  SourceLoc loc;
};

[[noreturn]] void panic_fmt(fmt::Args args, SourceLoc loc = SourceLoc::current());

inline void assert_(bool cond, fmt::Args args, SourceLoc loc = SourceLoc::current());

inline void assert_eq(const auto& a, const auto& b, SourceLoc loc = SourceLoc::current()) {
  if (a == b) return;
  panic_fmt({"assert failed: `left == right`\n  left: {},\n right: {}", a, b}, loc);
}

inline void assert_ne(const auto& a, const auto& b, SourceLoc loc = SourceLoc::current()) {
  if (a != b) return;
  panic_fmt({"assert failed: `left != right`\n  left: {},\n right: {}", a, b}, loc);
}

inline void assert_lt(const auto& a, const auto& b, SourceLoc loc = SourceLoc::current()) {
  if (a < b) return;
  panic_fmt({"assert failed: `left < right`\n  left: {},\n right: {}", a, b}, loc);
}

inline void assert_le(const auto& a, const auto& b, SourceLoc loc = SourceLoc::current()) {
  if (a <= b) return;
  panic_fmt({"assert failed: `left <= right`\n  left: {},\n right: {}", a, b}, loc);
}

inline void assert_gt(const auto& a, const auto& b, SourceLoc loc = SourceLoc::current()) {
  if (a > b) return;
  panic_fmt({"assert failed: `left > right`\n  left: {},\n right: {}", a, b}, loc);
}

inline void assert_ge(const auto& a, const auto& b, SourceLoc loc = SourceLoc::current()) {
  if (a >= b) return;
  panic_fmt({"assert failed: `left >= right`\n  left: {},\n right: {}", a, b}, loc);
}

inline void assert_flt_eq(f64 a, f64 b, f64 eps = 1e-12, SourceLoc loc = SourceLoc::current()) {
  if (__builtin_fabs(a - b) < eps) return;
  panic_fmt({"assert failed: `left == right`\n  left: {},\n right: {}", a, b}, loc);
}

inline void assert_flt_ne(f64 a, f64 b, f64 eps = 1e-12, SourceLoc loc = SourceLoc::current()) {
  if (!(__builtin_fabs(a - b) < eps)) return;
  panic_fmt({"assert failed: `left != right`\n  left: {},\n right: {}", a, b}, loc);
}

}  // namespace sfc::panic

namespace sfc {

using panic::panic_fmt;

using panic::assert_;
using panic::assert_eq;
using panic::assert_ne;
using panic::assert_lt;
using panic::assert_le;
using panic::assert_gt;
using panic::assert_ge;
using panic::assert_flt_eq;
using panic::assert_flt_ne;

}  // namespace sfc
