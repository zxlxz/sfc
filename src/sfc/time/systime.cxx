#include "sfc/time/systime.h"

#include "sfc/test.h"

namespace sfc::time {

SFC_TEST(system_time_components) {
  const auto time = SystemTime{3'456'789};

  sfc::assert_eq(time.as_secs(), u64{3});
  sfc::assert_eq(time.subsec_millis(), u32{456});
  sfc::assert_eq(time.subsec_micros(), u32{456'789});
  sfc::assert_eq(time.subsec_nanos(), u32{456'789'000});
}

SFC_TEST(system_time_arithmetic) {
  const auto earlier = SystemTime{1'000'000};
  const auto later = SystemTime{3'500'000};
  const auto duration = Duration::from_micros(2'500'000);

  sfc::assert_eq(earlier + duration, later);
  sfc::assert_eq(later - duration, earlier);
  sfc::assert_eq(later - earlier, duration);
  sfc::assert_lt(earlier, later);
}

SFC_TEST(system_time_saturating_subtraction) {
  const auto earlier = SystemTime{1'000};
  const auto later = SystemTime{2'000};
  const auto duration = Duration::from_micros(3'000);

  sfc::assert_eq(earlier - duration, SystemTime{});
  sfc::assert_eq(earlier - later, Duration{});
}

SFC_TEST(system_time_now_and_elapsed) {
  const auto now = SystemTime::now();
  const auto elapsed = now.elapsed();

  sfc::assert_ge(now._micros, u64{1});
  sfc::assert_ge(elapsed.as_micros(), u64{0});
}

}  // namespace sfc::time
