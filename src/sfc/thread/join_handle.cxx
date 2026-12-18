#include "sfc/thread.h"

#include "sfc/io.h"
#include "sfc/test/test.h"

namespace sfc::thread::test {

SFC_TEST(spawn) {
  auto n1 = 0;
  auto n2 = 0;

  {
    auto scope = thread::Scope{};
    (void)scope.spawn([&]() { n1 += 1; });
    (void)scope.spawn([&]() { n2 += 1; });
  }

  sfc::assert_eq(n1, 1);
  sfc::assert_eq(n2, 1);
}

SFC_TEST(join) {
  auto thrd = thread::spawn([] {}).unwrap();
  sfc::assert_eq(thrd.join().unwrap(), true);
  sfc::assert_eq(thrd.join().unwrap_err(), Error::NotJoinable);
}

SFC_TEST(join_panicked) {
  auto thrd = thread::spawn([] { panic::panic_fmt({"worker panicked"}); }).unwrap();
  sfc::assert_eq(thrd.join().unwrap(), false);
  sfc::assert_eq(thrd.join().unwrap_err(), Error::NotJoinable);
}

}  // namespace sfc::thread::test
