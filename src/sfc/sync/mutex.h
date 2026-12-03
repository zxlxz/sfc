#pragma once

#include "sfc/sync/atomic.h"

namespace sfc::sync {

struct RawMutex {
  Atomic<u32> _state{0};

 public:
  void lock();
  void unlock();
  auto try_lock() -> bool;
};

class Mutex {
  mutable RawMutex _inn;

 public:
  Mutex() = default;
  Mutex(Mutex&&) noexcept = default;
  Mutex(const Mutex&) = delete;

 public:
  class Guard;
  auto lock() const noexcept -> Guard;
  auto try_lock() const noexcept -> Option<Guard>;
};

class Mutex::Guard {
  friend class Mutex;
  friend class Condvar;
  RawMutex* _mtx{nullptr};
  Guard(RawMutex& mtx) noexcept;

 public:
  ~Guard() noexcept;
  Guard(Guard&&) noexcept;
  Guard& operator=(Guard&&) noexcept;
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
  friend class ReentrantLock;
  Inn* _inn{nullptr};
  Guard(Inn& inn) noexcept;

 public:
  ~Guard() noexcept;
  Guard(Guard&& other) noexcept;
  Guard& operator=(Guard&&) noexcept;
};

}  // namespace sfc::sync
