#include "sfc/thread.h"

#include "sfc/io.h"
#include "sfc/test.h"

namespace sfc::thread {

SFC_TEST(spawn) {
  auto n1 = 0;
  auto n2 = 0;

  {
    auto scope = thread::Scope{};
    (void)scope.spawn([&]() { n1 += 1; });
    (void)scope.spawn([&]() { n2 += 1; });
  }

  test::assert_eq(n1, 1);
  test::assert_eq(n2, 1);
}

SFC_TEST(join) {
  auto thrd = thread::spawn([] {}).unwrap();
  test::assert_eq(thrd.join().unwrap(), true);
  test::assert_eq(thrd.join().unwrap_err(), Error::NotJoinable);
}

SFC_TEST(join_panicked) {
  auto thrd = thread::spawn([] { throw 0; }).unwrap();
  test::assert_eq(thrd.join().unwrap(), false);
  test::assert_eq(thrd.join().unwrap_err(), Error::NotJoinable);
}

SFC_TEST(scope_join) {
  auto value = 0;
  auto scope = thread::Scope{};
  scope.spawn([&]() { value = 42; }).unwrap();

  scope.join().unwrap();
  test::assert_eq(value, 42);
  scope.join().unwrap();
  scope.spawn([&]() { value = 84; }).unwrap();
  scope.join().unwrap();
  test::assert_eq(value, 84);
}

SFC_TEST(scope_join_panicked) {
  auto value = true;
  auto scope = thread::Scope{};
  scope.spawn([] { throw 0; }).unwrap();
  scope.spawn([&]() { value = false; }).unwrap();
  thread::sleep_ms(1);

  test::assert_eq(scope.join().err(), Option{Error::RuntimeError});
  test::assert_eq(value, false);
  test::assert_eq(scope.join().err(), option::None{});
}

SFC_TEST(scope_joins_during_unwind) {
  auto value = 0;
  try {
    auto scope = thread::Scope{};
    scope.spawn([&]() { value = 42; }).unwrap();
    throw 0;
  } catch (int) {
    test::assert_eq(value, 42);
  }
}

}  // namespace sfc::thread
