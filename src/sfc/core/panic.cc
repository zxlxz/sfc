#include "sfc/core/panic.h"
#include "sfc/core/fmt.h"
#include "sfc/sys/io.h"
#include "sfc/sys/backtrace.h"

namespace sfc::panic {

struct Buf {
  static constexpr u32 kBufSize = 1024;
  u8 _buf[kBufSize];
  usize _len = 0;

 public:
  void write_str(Str s) noexcept {
    const auto n = cmp::min(s._len, kBufSize - _len);
    __builtin_memcpy(_buf + _len, s._ptr, n);
    _len += n;
  }
};

template <class... U>
void dump(const fmt::Fmts<sizeof...(U)>& fmts, const U&... args) {
  auto buf = Buf{};
  fmt::write(buf, fmts, args...);

  auto sys_out = sys::Stderr();
  (void)sys_out.write({buf._buf, buf._len});
}

void SourceLoc::fmt(fmt::Formatter& f) const {
  f.write_fmt({"{}:{}", Str::from_cstr(file), line});
}

void panic_imp(str::Str msg, SourceLoc loc) {
  dump("thread panicked at {}\n", loc);
  dump("{}\n", msg);

  auto bt = sys::Backtrace::capture();
  for (auto idx : Range{bt.len()}) {
    auto frame = bt.frame(idx);
    dump(" {2}: {}\n", idx, frame.func);
  }

  throw PanicError{loc};
}

void panic_fmt(fmt::Args msg, SourceLoc loc) {
  dump("thread panicked at {}\n", loc);
  dump("{}\n", msg);

  auto bt = sys::Backtrace::capture();
  for (auto idx : Range{bt.len()}) {
    auto frame = bt.frame(idx);
    dump(" {2}: {}\n", idx, frame.func);
  }

  throw PanicError{loc};
}

}  // namespace sfc::panic
