#include "sfc/test.h"

namespace sfc::ops::test {

SFC_TEST(fn) {
  // ptr-func
  {
    int (*f)(int) = [](int x) { return x + 1; };
    auto fn = ops::Fn<int(int)>{f};
    sfc::assert_eq(fn(1), 2);
  }

  // lambda-func
  {
    auto f = [](int x) { return x + 1; };
    auto fn = ops::Fn<int(int)>{f};
    sfc::assert_eq(fn(1), 2);
  }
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
  sfc::assert_eq(fn(1), 3);

  auto mut_s = S{};
  auto fn_mut = ops::Fn<int(int)>{mut_s};
  sfc::assert_eq(fn_mut(1), 2);
}

}  // namespace sfc::ops::test
