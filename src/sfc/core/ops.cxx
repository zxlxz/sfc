#include "sfc/test.h"

namespace sfc::ops {

SFC_TEST(fn) {
  // ptr-func
  {
    int (*f)(int) = [](int x) { return x + 1; };
    auto fn = ops::Fn<int(int)>{f};
    test::assert_eq(fn(1), 2);
  }

  // lambda-func
  {
    auto f = [](int x) { return x + 1; };
    auto fn = ops::Fn<int(int)>{f};
    test::assert_eq(fn(1), 2);
  }
}

SFC_TEST(fn_copy) {
  auto add = [offset = 2](int x) { return x + offset; };
  auto fn = [&] {
    auto original = ops::Fn<int(int)>{add};
    return ops::Fn<int(int)>{original};
  }();
  test::assert_eq(fn(1), 3);
}

SFC_TEST(member_fn) {
  struct S {
    int operator()(int x) {
      return x + 1;
    }
    int operator()(int x) const {
      return x + 2;
    }
  };
  const auto s = S{};
  auto fn = ops::Fn<int(int)>{s};
  test::assert_eq(fn(1), 3);

  auto mut_s = S{};
  auto fn_mut = ops::Fn<int(int)>{mut_s};
  test::assert_eq(fn_mut(1), 2);
}

SFC_TEST(for_each) {
  int vals[2] = {0};
  // for_each(0)
  ops::for_each<0>([&](auto I) { vals[I.VALUE] = I.VALUE + 1; });
  test::assert_eq(vals[0], 0);
  test::assert_eq(vals[1], 0);

  // for_each(1)
  ops::for_each<1>([&](auto I) { vals[I.VALUE] = I.VALUE + 1; });
  test::assert_eq(vals[0], 1);
  test::assert_eq(vals[1], 0);

  // for_each(2)
  ops::for_each<2>([&](auto I) { vals[I.VALUE] = I.VALUE + 1; });
  test::assert_eq(vals[0], 1);
  test::assert_eq(vals[1], 2);
}

SFC_TEST(reduce) {
  auto sum = [](auto a, auto b) { return a + b.VALUE; };

  const auto accum_0 = ops::reduce<0>(100U, sum);
  test::assert_eq(accum_0, 100U);

  const auto accum_1 = ops::reduce<1>(100U, sum);
  test::assert_eq(accum_1, 100U);

  const auto accum_2 = ops::reduce<2>(100U, sum);
  test::assert_eq(accum_2, 101U);
}

}  // namespace sfc::ops
