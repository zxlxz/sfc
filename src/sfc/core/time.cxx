#include "sfc/test.h"
#include "sfc/io.h"

namespace sfc::time {

SFC_TEST(duration_from) {
  const auto a = Duration::from_secs(1);
  test::assert_eq(a._nanos, 1000000000U);

  const auto b = Duration::from_millis(1);
  test::assert_eq(b._nanos, 1000000U);

  const auto c = Duration::from_micros(1);
  test::assert_eq(c._nanos, 1000U);

  const auto d = Duration::from_nanos(1);
  test::assert_eq(d._nanos, 1U);

  const auto e = Duration::from_secs_f32(1.5F);
  test::assert_eq(e._nanos, 1500000000U);

  const auto f = Duration::from_secs_f64(1.5);
  test::assert_eq(f._nanos, 1500000000U);
}

SFC_TEST(duration_as) {
  const auto t = Duration::from_millis(15);
  test::assert_eq(t.as_secs(), 0U);
  test::assert_eq(t.as_nanos(), 15000000U);
  test::assert_eq(t.as_millis(), 15U);
  test::assert_eq(t.as_micros(), 15000U);

  test::assert_flt_eq(t.as_secs_f32(), 0.015, 1e-6);
  test::assert_flt_eq(t.as_secs_f64(), 0.015, 1e-10);
}

SFC_TEST(duration_subsec) {
  const auto t = Duration::from_millis(15);
  test::assert_eq(t.subsec_millis(), 15U);
  test::assert_eq(t.subsec_micros(), 15000U);
  test::assert_eq(t.subsec_nanos(), 15000000U);
}

SFC_TEST(duration_cmp) {
  const auto a = Duration::from_millis(15);
  const auto b = Duration::from_millis(20);

  test::assert_eq(a < b, true);
  test::assert_eq(a > b, false);
  test::assert_eq(a <= b, true);
  test::assert_eq(a >= b, false);

  test::assert_eq(b < a, false);
  test::assert_eq(b > a, true);
  test::assert_eq(b <= a, false);
  test::assert_eq(b >= a, true);

  test::assert_eq(a == b, false);
  test::assert_eq(a != b, true);
}

SFC_TEST(duration_fmt) {
  io::println("1.5s => {}", Duration::from_secs_f32(1.5F));
  io::println("15ms => {}", Duration::from_millis(15));
  io::println("15us => {}", Duration::from_micros(15));
  io::println("15ns => {}", Duration::from_nanos(15));
}

}  // namespace sfc::time
