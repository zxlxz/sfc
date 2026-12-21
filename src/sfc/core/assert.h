#pragma once

#include "sfc/core/panic.h"

namespace sfc {

inline void assert_(bool cond, fmt::Args args, SourceLoc loc = SourceLoc::current()) {
  if (cond) return;
  panic::panic_fmt(args, loc);
}

inline void assert_eq(const auto& a, const auto& b, SourceLoc loc = SourceLoc::current()) {
  if (a == b) return;
  panic::panic_fmt({"assert failed: `left == right`\n  left: {},\n right: {}", a, b}, loc);
}

inline void assert_ne(const auto& a, const auto& b, SourceLoc loc = SourceLoc::current()) {
  if (a != b) return;
  panic::panic_fmt({"assert failed: `left != right`\n  left: {},\n right: {}", a, b}, loc);
}

inline void assert_lt(const auto& a, const auto& b, SourceLoc loc = SourceLoc::current()) {
  if (a < b) return;
  panic::panic_fmt({"assert failed: `left < right`\n  left: {},\n right: {}", a, b}, loc);
}

inline void assert_le(const auto& a, const auto& b, SourceLoc loc = SourceLoc::current()) {
  if (a <= b) return;
  panic::panic_fmt({"assert failed: `left <= right`\n  left: {},\n right: {}", a, b}, loc);
}

inline void assert_gt(const auto& a, const auto& b, SourceLoc loc = SourceLoc::current()) {
  if (a > b) return;
  panic::panic_fmt({"assert failed: `left > right`\n  left: {},\n right: {}", a, b}, loc);
}

inline void assert_ge(const auto& a, const auto& b, SourceLoc loc = SourceLoc::current()) {
  if (a >= b) return;
  panic::panic_fmt({"assert failed: `left >= right`\n  left: {},\n right: {}", a, b}, loc);
}

inline void assert_flt_eq(f64 a, f64 b, f64 eps = 1e-12, SourceLoc loc = SourceLoc::current()) {
  if (__builtin_fabs(a - b) < eps) return;
  panic::panic_fmt({"assert failed: `left == right`\n  left: {},\n right: {}", a, b}, loc);
}

inline void assert_flt_ne(f64 a, f64 b, f64 eps = 1e-12, SourceLoc loc = SourceLoc::current()) {
  if (!(__builtin_fabs(a - b) < eps)) return;
  panic::panic_fmt({"assert failed: `left != right`\n  left: {},\n right: {}", a, b}, loc);
}

}  // namespace sfc
