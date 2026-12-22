#include "sfc/time/instant.h"

#include "sfc/test.h"

namespace sfc::time {

SFC_TEST(instant_arithmetic) {
  const auto earlier = Instant{1'000};
  const auto later = Instant{3'500};
  const auto duration = Duration::from_nanos(2'500);

  sfc::assert_eq(earlier + duration, later);
  sfc::assert_eq(later - duration, earlier);
  sfc::assert_eq(later - earlier, duration);
  sfc::assert_lt(earlier, later);
  sfc::assert_eq(earlier, Instant{1'000});
}

SFC_TEST(instant_saturating_subtraction) {
  const auto earlier = Instant{1'000};
  const auto later = Instant{2'000};
  const auto duration = Duration::from_nanos(3'000);

  sfc::assert_eq(earlier - duration, Instant{});
  sfc::assert_eq(earlier - later, Duration{});
}

SFC_TEST(instant_now_and_elapsed) {
  const auto now = Instant::now();
  const auto elapsed = now.elapsed();

  sfc::assert_ge(now._nanos, u64{1});
  sfc::assert_ge(elapsed.as_nanos(), u64{0});
}

}  // namespace sfc::time
