#include "sfc/test/test.h"
#include "sfc/io.h"
#include "sfc/thread.h"
#include "sfc/thread.h"

namespace sfc::thread::test {

SFC_TEST(sleep) {
  constexpr u32 MS[] = {0, 1, 10};
  constexpr u32 kMaxDiffUs = 5000;

  for (const auto ms : MS) {
    const auto sleep_us = usize{ms} * 1000;
    const auto start = time::SystemTime::now();
    thread::sleep(time::Duration::from_millis(ms));
    const auto elapsed = start.elapsed();

    const auto elapsed_us = elapsed.as_micros();
    io::println("sleep {}ms => {}us", ms, elapsed_us);

    sfc::assert_ge(elapsed_us, sleep_us);
    sfc::assert_lt(elapsed_us, sleep_us + kMaxDiffUs);
  }
}

}  // namespace sfc::thread::test
