#include "sfc/test/test.h"
#include "sfc/io.h"
#include "sfc/thread.h"
#include "sfc/thread.h"

namespace sfc::thread::test {

SFC_TEST(sleep) {
  static constexpr u32 MS[] = {0, 1, 5};

  for (const auto ms : MS) {
    const auto start = time::SystemTime::now();
    thread::sleep(time::Duration::from_millis(ms));
    const auto elapsed = start.elapsed();

    const auto elapsed_us = elapsed.as_micros();
    io::println("sleep {}ms => {}us", ms, elapsed_us);

    sfc::assert_ge(elapsed_us, usize{ms} * 1000);
    // high-res timer wakes within ~1ms of the deadline
    sfc::assert_lt(elapsed_us, usize{ms} * 1000 + 2000);
  }
}

SFC_TEST(sleep_sub_ms) {
  const auto start = time::SystemTime::now();
  thread::sleep(time::Duration::from_micros(1500));
  const auto elapsed_us = start.elapsed().as_micros();

  io::println("sleep 1.5ms => {}us", elapsed_us);
  sfc::assert_ge(elapsed_us, 1500UZ);
  sfc::assert_lt(elapsed_us, 3500UZ);
}

}  // namespace sfc::thread::test
