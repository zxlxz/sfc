#pragma once

#include "sfc/sync/atomic.h"

namespace sfc::sync {

class RawMutex {
  Atomic<u32> _state{0};

 public:
  void lock();
  void unlock();
  auto try_lock() -> bool;
};

class Mutex {
  struct Inn : RawMutex {};
  mutable Inn _inn;

 public:
  Mutex() = default;
  Mutex(Mutex&&) noexcept = default;

 public:
  class Guard;
  auto lock() const noexcept -> Guard;
  auto try_lock() const noexcept -> Option<Guard>;
};

class Mutex::Guard {
  Inn* _inn{nullptr};

 public:
  Guard(Inn& inn) noexcept;
  ~Guard() noexcept;
  Guard(Guard&&) noexcept;

  auto inner() -> RawMutex*;
};

class ReentrantLock {
  struct Inn {
    RawMutex _mtx{};
    Atomic<u32> _tid{0};
    Atomic<u32> _cnt{0};
  };
  mutable Inn _inn;

 public:
  ReentrantLock() = default;
  ReentrantLock(ReentrantLock&&) noexcept = default;
  ReentrantLock(const ReentrantLock&) = delete;

 public:
  class Guard;
  auto lock() const noexcept -> Guard;
  auto try_lock() const noexcept -> Option<Guard>;
};

class ReentrantLock::Guard {
  Inn* _inn{nullptr};

 public:
  Guard(Inn& inn) noexcept;
  ~Guard() noexcept;
  Guard(Guard&& other) noexcept;
};

}  // namespace sfc::sync
