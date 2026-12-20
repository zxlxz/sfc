#include "sfc/test.h"
#include "sfc/core/tuple.h"

namespace sfc::tuple {

SFC_TEST(visit) {
  const auto t = Tuple{1, 2.0, Str{"abc"}};
  test::assert_eq(t._0, 1);
  test::assert_eq(t._1, 2.0);
  test::assert_eq(t._2, Str{"abc"});
}

SFC_TEST(bind) {
  auto a = 1;
  auto b = 2.0;
  auto c = Str{"abc"};
  auto t = bind(a, b, c);
  static_assert(trait::same_<decltype(t), Tuple<int&, double&, Str&>>);
  test::assert_eq(t._0, 1);
  test::assert_eq(t._1, 2.0);
  test::assert_eq(t._2, Str{"abc"});
}

SFC_TEST(unpack) {
  const auto t = Tuple{1, 2.0};
  auto [a, b] = t;
  test::assert_eq(a, 1);
  test::assert_eq(b, 2.0);
}

SFC_TEST(fmt) {
  const auto t = Tuple{1, 2, 3};
  test::assert_eq(string::format("{}", t), "(1, 2, 3)");
}

}  // namespace sfc::tuple
