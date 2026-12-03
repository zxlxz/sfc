#pragma once

#include "sfc/sync/mutex.h"

namespace sfc::sync {

class Condvar {
  Atomic<u32> _seq{0};
  Atomic<u32> _waiters{0};

 public:
  Condvar() = default;
  Condvar(Condvar&&) noexcept = default;
  Condvar(const Condvar&) = delete;

 public:
  void notify_one() noexcept;
  void notify_all() noexcept;

  void wait(Mutex::Guard& lock) noexcept;
  auto wait_timeout(Mutex::Guard& lock, time::Duration dur) noexcept -> bool;

  void wait_while(Mutex::Guard& lock, auto&& cond) {
    while (auto x = cond()) {
      this->wait(lock);
    }
  }
};

}  // namespace sfc::sync
