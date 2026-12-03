#include "sfc/sync/mutex.h"
#include "sfc/sys/sync.h"
#include "sfc/sys/thread.h"

namespace sfc::sync {

using enum Ordering;
enum { kUnlocked = 0, kLocked = 1, kContended = 2 };

void RawMutex::lock() {
  if (_state.compare_exchange<Acquire, Relaxed>(kUnlocked, kLocked)) {
    return;
  }

  while (_state.exchange<Ordering::Acquire>(kContended) != kUnlocked) {
    sys::futex_wait(_state, kContended);
  }
}

auto RawMutex::try_lock() -> bool {
  return _state.compare_exchange<Acquire, Relaxed>(kUnlocked, kLocked);
}

void RawMutex::unlock() {
  if (_state.exchange<Release>(kUnlocked) == kContended) {
    sys::futex_wake_one(_state);
  }
}

auto Mutex::lock() const noexcept -> Guard {
  _inn.lock();
  return Guard{_inn};
}

auto Mutex::try_lock() const noexcept -> Option<Guard> {
  const auto ret = _inn.try_lock();
  if (!ret) {
    return None{};
  }
  return Guard{_inn};
}

Mutex::Guard::Guard(RawMutex& mtx) noexcept : _mtx{&mtx} {}

Mutex::Guard::~Guard() noexcept {
  _mtx ? _mtx->unlock() : void();
}

Mutex::Guard::Guard(Guard&& other) noexcept : _mtx{mem::take(other._mtx)} {}

Mutex::Guard& Mutex::Guard::operator=(Guard&& other) noexcept {
  mem::swap(*this, other);
  return *this;
}

auto ReentrantLock::lock() const noexcept -> Guard {
  const auto tid = sys::this_thread::id();

  if (tid == _inn._tid.load<Ordering::Relaxed>()) {
    _inn._cnt.fetch_add<Ordering::Relaxed>(1);
  } else {
    _inn._mtx.lock();
    _inn._tid.store<Ordering::Relaxed>(tid);
    _inn._cnt.store<Ordering::Relaxed>(1);
  }
  return Guard{_inn};
}

auto ReentrantLock::try_lock() const noexcept -> Option<Guard> {
  const auto tid = sys::this_thread::id();

  if (_inn._tid.load<Ordering::Relaxed>() != tid) {
    if (!_inn._mtx.try_lock()) {
      return None{};
    }
    _inn._tid.store<Ordering::Relaxed>(tid);
    _inn._cnt.store<Ordering::Relaxed>(1);
  } else {
    _inn._cnt.fetch_add<Ordering::Relaxed>(1);
  }
  return Guard{_inn};
}

ReentrantLock::Guard::Guard(Inn& inn) noexcept : _inn{&inn} {}

ReentrantLock::Guard::Guard(Guard&& other) noexcept : _inn{mem::take(other._inn)} {}

ReentrantLock::Guard::~Guard() noexcept {
  if (_inn == nullptr) {
    return;
  }

  if (_inn->_cnt.fetch_sub<Ordering::Relaxed>(1) == 1) {
    _inn->_tid.store<Ordering::Relaxed>(0);
    _inn->_mtx.unlock();
  }
}

ReentrantLock::Guard& ReentrantLock::Guard::operator=(Guard&& other) noexcept {
  mem::swap(*this, other);
  return *this;
}

}  // namespace sfc::sync
