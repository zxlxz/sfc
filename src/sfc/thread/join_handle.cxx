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
  auto thrd = thread::spawn([] { throw 0; }).unwrap();
  sfc::assert_eq(thrd.join().unwrap(), false);
  sfc::assert_eq(thrd.join().unwrap_err(), Error::NotJoinable);
}

SFC_TEST(scope_join) {
  auto value = 0;
  auto scope = thread::Scope{};
  scope.spawn([&]() { value = 42; }).unwrap();

  scope.join().unwrap();
  sfc::assert_eq(value, 42);
  scope.join().unwrap();
  scope.spawn([&]() { value = 84; }).unwrap();
  scope.join().unwrap();
  sfc::assert_eq(value, 84);
}

SFC_TEST(scope_join_panicked) {
  auto value = true;
  auto scope = thread::Scope{};
  scope.spawn([] { throw 0; }).unwrap();
  scope.spawn([&]() { value = false; }).unwrap();
  thread::sleep_ms(1);

  sfc::assert_eq(scope.join().err(), Option{Error::RuntimeError});
  sfc::assert_eq(value, false);
  sfc::assert_eq(scope.join().err(), option::None{});
}

SFC_TEST(scope_joins_during_unwind) {
  auto value = 0;
  try {
    auto scope = thread::Scope{};
    scope.spawn([&]() { value = 42; }).unwrap();
    throw 0;
  } catch (int) {
    sfc::assert_eq(value, 42);
  }
}

}  // namespace sfc::thread::test
