#include "sfc/test.h"

namespace sfc::boxed {

SFC_TEST(obj) {
  auto b1 = box(42);
  test::assert_eq(*b1, 42);

  auto b2 = box(43);
  test::assert_eq(*b2, 43);

  mem::swap(b1, b2);
  test::assert_eq(*b1, 43);
  test::assert_eq(*b2, 42);
}

SFC_TEST(fun) {
  auto f1 = [](int x) { return 10 * x; };

  auto b1 = Box<int(int)>::new_(f1);
  test::assert_eq(b1(1), 10);

  auto b2 = mem::move(b1);
  test::assert_eq(b2(2), 20);
}

}  // namespace sfc::boxed
