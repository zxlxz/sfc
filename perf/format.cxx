#include <cstdio>
#include <format>
#include <iterator>
#include <string>

#include "sfc/test.h"
#include "sfc/alloc.h"
#include "test.h"

namespace sfc::fmt::perf {

// All variants write into a reused buffer, so the timing excludes allocation.
SFC_TEST(mixed_args) {
  constexpr auto kRound = 100'000U;
  constexpr auto kExpect = Str{"99999 abc 49999.500"};

  {
    char buf[64] = {};
    perf_test_n("sprintf", kRound, [&](u32 idx) {
      std::snprintf(buf, sizeof buf, "%u %s %.3f", idx, "abc", f64(idx) * 0.5);
    });
    sfc::assert_eq(Str{buf}, kExpect);
  }

  {
    std::string buf;
    buf.reserve(64);
    perf_test_n("std::format", kRound, [&](u32 idx) {
      buf.clear();
      std::format_to(std::back_inserter(buf), "{} {} {:.3f}", idx, "abc", f64(idx) * 0.5);
    });
    sfc::assert_eq(Str{buf.data(), buf.size()}, kExpect);
  }

  {
    auto buf = String::with_capacity(64);
    perf_test_n("sfc::write", kRound, [&](u32 idx) {
      buf.clear();
      sfc::fmt::write(buf, "{} {} {.3}", idx, "abc", f64(idx) * 0.5);
    });
    sfc::assert_eq(buf.as_str(), kExpect);
  }
}

}  // namespace sfc::fmt::perf
