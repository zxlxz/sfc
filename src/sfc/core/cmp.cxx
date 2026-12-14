#include "sfc/test.h"
#include "sfc/core/cmp.h"

namespace sfc::cmp::test {

SFC_TEST(max) {
  static_assert(cmp::max(0, -1) == 0);
  static_assert(cmp::max(1, 2) == 2);
}

SFC_TEST(min) {
  static_assert(cmp::min(0, -1) == -1);
  static_assert(cmp::min(1, 2) == 1);
}

}  // namespace sfc::cmp::test
