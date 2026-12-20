#include "sfc/test.h"
#include "sfc/thread.h"
#include "sfc/sync/ringbuf.h"

namespace sfc::sync::ringbuf {

SFC_TEST(base) {
  auto mq = RingBuf<u32>::with_capacity(4);

  const auto r0 = mq.pop();
  test::assert_eq(r0, Option<u32>{});

  for (auto i = 0U; i < 4U; ++i) {
    test::assert_eq(mq.push(i), Option<u32>{});
  }

  for (auto i = 0U; i < 4U; ++i) {
    const auto val = mq.pop();
    test::assert_eq(val, Option{i});
  }

  test::assert_eq(mq.pop(), Option<u32>{});
}

SFC_TEST(push_full) {
  const auto cap = 4U;
  auto mq = RingBuf<u32>::with_capacity(cap);
  for (auto i = 0U; i < cap; ++i) {
    test::assert_eq(mq.push(i), Option<u32>{});
  }
  test::assert_eq(mq.is_empty(), false);
  test::assert_eq(mq.is_full(), true);

  auto val = cap + 1;
  test::assert_eq(mq.push(val), Option{cap + 1});  // full
  test::assert_eq(mq.is_full(), true);

  for (auto i = 0U; i < cap; ++i) {
    const auto val = mq.pop();
    test::assert_eq(val, Option{i});

    test::assert_eq(mq.is_full(), false);
    test::assert_eq(mq.push(cap + i), Option<u32>{});
    test::assert_eq(mq.is_full(), true);
  }

  for (auto i = 0U; i < cap; ++i) {
    test::assert_eq(mq.pop(), Option{cap + i});
  }
}

SFC_TEST(clear) {
  auto mq = RingBuf<int>::with_capacity(5);
  for (auto i = 0; i < 5; ++i) {
    (void)mq.push(i);
  }

  mq.clear();
  test::assert_eq(mq.pop(), Option<int>{});

  test::assert_eq(mq.push(42), Option<int>{});
  const auto val = mq.pop();
  test::assert_eq(val, Option{42});
}

SFC_TEST(fifo_order) {
  auto mq = RingBuf<int>::with_capacity(16);

  for (auto i = 0; i < 10; ++i) {
    (void)mq.push(i);
  }

  for (auto i = 0; i < 10; ++i) {
    const auto val = mq.pop();
    test::assert_eq(val, Option{i});
  }
}

SFC_TEST(mpmc_s1r1) {
  static const auto CNT = 100U;
  auto mq = RingBuf<u32>::with_capacity(100);

  auto recv_cnt = 0U;
  auto recv_sum = 0U;

  auto sender = [&]() {
    for (auto i = 0U; i < CNT; ++i) {
      while (mq.push(i).is_some()) {
        thread::yield_now();
      }
    }
  };

  auto receiver = [&]() {
    for (auto i = 0U; i < CNT; ++i) {
      auto val = mq.pop();
      while (!val) {
        thread::yield_now();
        val = mq.pop();
      }
      recv_cnt += 1;
      recv_sum += *val;
    }
  };

  {
    auto scope = thread::Scope{};
    scope.spawn([&]() { sender(); }).unwrap();
    scope.spawn([&]() { receiver(); }).unwrap();
  }

  test::assert_eq(recv_cnt, CNT);
  test::assert_eq(recv_sum, CNT * (CNT - 1) / 2);
}

SFC_TEST(mpmc_s2r2) {
  static const auto CNT = 50;
  auto mq = RingBuf<int>::with_capacity(100);

  auto recv_cnt = Atomic{0U};
  auto recv_sum = Atomic{0};

  auto sender = [&](int k) {
    for (auto i = 0; i < CNT; ++i) {
      while (mq.push(k * i).is_some()) {
        thread::yield_now();
      }
    }
  };

  auto receiver = [&]() {
    for (auto i = 0; i < CNT; ++i) {
      auto val = mq.pop();
      while (!val) {
        thread::yield_now();
        val = mq.pop();
      }
      recv_cnt.fetch_add(1);
      recv_sum.fetch_add(*val);
    }
  };

  {
    auto scope = thread::Scope{};
    scope.spawn([&]() { sender(+1); }).unwrap();
    scope.spawn([&]() { sender(-1); }).unwrap();
    scope.spawn([&]() { receiver(); }).unwrap();
    scope.spawn([&]() { receiver(); }).unwrap();
  }

  test::assert_eq(recv_cnt.load(), 2 * u32{CNT});
  test::assert_eq(recv_sum.load(), 0);
}

}  // namespace sfc::sync::ringbuf
