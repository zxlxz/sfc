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

[[noreturn]] void panic_imp(str::Str msg, SourceLoc loc = SourceLoc::current());
[[noreturn]] void panic_fmt(fmt::Args args, SourceLoc loc = SourceLoc::current());

}  // namespace sfc::panic

namespace sfc {
using panic::SourceLoc;
using panic::PanicError;
}  // namespace sfc
