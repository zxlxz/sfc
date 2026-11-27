#include <errno.h>
#include <pthread.h>

#include "sfc/sys/posix/sync.h"

namespace sfc::sys::posix {

class CondAttr {
  friend class Condvar;
  pthread_condattr_t _raw;

 public:
#ifdef __APPLE__
  static constexpr auto kClockId = CLOCK_REALTIME;
#else
  static constexpr auto kClockId = CLOCK_MONOTONIC;
#endif

 public:
  explicit CondAttr() {
    (void)::pthread_condattr_init(&_raw);

#ifndef __APPLE__
    (void)::pthread_condattr_setclock(&_raw, kClockId);
#endif
  }

  ~CondAttr() {
    (void)::pthread_condattr_destroy(&_raw);
  }

  CondAttr(const CondAttr&) = delete;
  CondAttr& operator=(const CondAttr&) = delete;
};

Mutex::Mutex() {
  (void)::pthread_mutex_init(&_raw, nullptr);
}

Mutex::~Mutex() {
  (void)::pthread_mutex_destroy(&_raw);
}

void Mutex::lock() {
  if (auto err = ::pthread_mutex_lock(&_raw); err != 0) {
    panic::panic_fmt({"sync::Mutex::lock: failed, err={}", err});
  }
}

void Mutex::unlock() {
  if (auto err = ::pthread_mutex_unlock(&_raw); err != 0) {
    panic::panic_fmt({"sync::Mutex::unlock: failed, err={}", err});
  }
}

auto Mutex::try_lock() -> bool {
  if (auto err = ::pthread_mutex_trylock(&_raw); err != 0) {
    if (err != EBUSY) {
      panic::panic_fmt({"sync::Mutex::try_lock: failed, err={}", err});
    }
    return false;
  }
  return true;
}

Condvar::Condvar() {
  auto attr = CondAttr{};
  (void)::pthread_cond_init(&_raw, &attr._raw);
}

Condvar::~Condvar() {
  (void)::pthread_cond_destroy(&_raw);
}

void Condvar::notify_one() {
  if (auto err = ::pthread_cond_signal(&_raw); err != 0) {
    panic::panic_fmt({"sync::Condvar::notify_one: failed, err={}", err});
  }
}

void Condvar::notify_all() {
  if (auto err = ::pthread_cond_broadcast(&_raw); err != 0) {
    panic::panic_fmt({"sync::Condvar::notify_all: failed, err={}", err});
  }
}

void Condvar::wait(Mutex& mtx) {
  if (auto err = ::pthread_cond_wait(&_raw, &mtx._raw); err != 0) {
    panic::panic_fmt({"sync::Condvar::wait: failed, err={}", err});
  }
}

auto Condvar::wait_timeout(Mutex& mtx, time::Duration dur) -> bool {
  struct timespec sys_time{};
  if (::clock_gettime(CondAttr::kClockId, &sys_time) == -1) {
    panic::panic_fmt({"sync::Condvar::wait_timeout: clock_gettime failed, err={}", errno});
  }

  sys_time.tv_sec += dur.as_secs();
  sys_time.tv_nsec += dur.subsec_nanos();
  if (sys_time.tv_nsec >= long(time::NANOS_PER_SEC)) {
    sys_time.tv_sec += 1;
    sys_time.tv_nsec -= long(time::NANOS_PER_SEC);
  }

  if (auto err = ::pthread_cond_timedwait(&_raw, &mtx._raw, &sys_time); err != 0) {
    if (err != ETIMEDOUT) {
      panic::panic_fmt({"sync::Condvar::wait_timeout: failed, err={}", err});
    }
    return false;
  }

  return true;
}

}  // namespace sfc::sys::posix
