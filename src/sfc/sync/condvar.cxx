#include "sfc/test/test.h"
#include "sfc/thread.h"
#include "sfc/sync/condvar.h"

namespace sfc::sync::test {

SFC_TEST(condvar_notify_one) {
  auto mtx = Mutex{};
  auto cv = Condvar{};
  auto ready = false;

  {
    auto scope = thread::Scope{};
    scope.spawn([&]() {
      auto lock = mtx.lock();
      while (!ready) {
        cv.wait(lock);
      }
    }).unwrap();

    thread::sleep_ms(5);

    {
      auto lock = mtx.lock();
      ready = true;
      cv.notify_one();
    }
  }

  thread::sleep_ms(5);
}

SFC_TEST(condvar_notify_all) {
  static constexpr auto kThreadCnt = 3U;
  auto mtx = Mutex{};
  auto cv = Condvar{};
  auto ready = false;
  auto finished = 0U;

  for (auto i = 0U; i < kThreadCnt; ++i) {
    (void)thread::spawn([&]() {
      auto lock = mtx.lock();
      while (!ready) {
        cv.wait(lock);
      }
      ++finished;
    }).unwrap();
  }

  thread::sleep_ms(5);

  {
    auto lock = mtx.lock();
    ready = true;
    cv.notify_all();
  }

  thread::sleep_ms(5);

  auto lock = mtx.lock();
  sfc::assert_eq(finished, kThreadCnt);
}

SFC_TEST(condvar_wait_timeout) {
  auto mtx = Mutex{};
  auto cv = Condvar{};
  auto ready = false;

  {
    auto lock = mtx.lock();
    auto result = cv.wait_timeout(lock, time::Duration::from_millis(10));
    sfc::assert_eq(result, false);
  }

  auto scope = thread::Scope{};
  scope.spawn([&]() {
    auto lock = mtx.lock();
    while (!ready) {
      auto result = cv.wait_timeout(lock, time::Duration::from_millis(100));
      if (!result) {
        return;
      }
    }
  }).unwrap();

  thread::sleep_ms(5);

  {
    auto lock = mtx.lock();
    ready = true;
    cv.notify_one();
  }
}

SFC_TEST(condvar_wait_while) {
  auto mtx = Mutex{};
  auto cv = Condvar{};
  auto count = 0U;

  auto scope = thread::Scope{};

  scope.spawn([&]() {
    auto lock = mtx.lock();
    cv.wait_while(lock, [&]() { return count < 5U; });
    sfc::assert_eq(count, 5U);
  }).unwrap();

  thread::sleep_ms(5);

  {
    auto lock = mtx.lock();
    for (auto i = 0U; i < 5U; ++i) {
      ++count;
      cv.notify_one();
      thread::sleep_ms(2);
    }
  }
}

SFC_TEST(condvar_producer_consumer) {
  static constexpr auto CNT = 10U;
  auto mtx = Mutex{};
  auto cv = Condvar{};

  auto list = List<int>::with_capacity(CNT);
  auto produced = 0U;
  auto consumed = 0U;

  {
    auto scope = thread::Scope{};
    scope.spawn([&]() {
      for (auto i = 0; i < (int)CNT; ++i) {
        auto lock = mtx.lock();
        cv.wait_while(lock, [&]() { return list.len() >= 5U; });
        list.push(i);
        ++produced;
        cv.notify_one();
      }
    }).unwrap();

    scope.spawn([&]() {
      for (auto i = 0; i < (int)CNT; ++i) {
        auto lock = mtx.lock();
        cv.wait_while(lock, [&]() { return list.is_empty(); });
        list.remove(0);
        ++consumed;
        cv.notify_one();
      }
    }).unwrap();
  }

  sfc::assert_eq(list.is_empty(), true);
  sfc::assert_eq(produced, CNT);
  sfc::assert_eq(consumed, CNT);
}

}  // namespace sfc::sync::test
