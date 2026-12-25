#pragma once

#include "sfc/core.h"
#include "sfc/time.h"
#include "sfc/io.h"

namespace sfc {

void perf_test(Str name, auto&& f) {
  const auto timer = time::Instant::now();
  f();
  const auto duration = timer.elapsed();
  io::print("{20}: {}\n", name, duration);
}

void perf_test_n(Str name, u32 cnt, auto&& f) {
  const auto timer = time::Instant::now();
  for (auto i : Range{cnt}) {
    f(i);
  }
  const auto duration = timer.elapsed();
  io::print("{20}: {}\n", name, duration);
}

}  // namespace sfc
