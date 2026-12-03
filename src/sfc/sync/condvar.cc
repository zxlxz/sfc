#include "sfc/sync/condvar.h"
#include "sfc/sys/sync.h"

namespace sfc::sync {

void Condvar::notify_one() noexcept {
  _seq.fetch_add<Ordering::SeqCst>(1);
  if (_waiters.load<Ordering::SeqCst>() > 0) {
    sys::futex_wake_one(_seq);
  }
}

void Condvar::notify_all() noexcept {
  _seq.fetch_add<Ordering::SeqCst>(1);
  if (_waiters.load<Ordering::SeqCst>() > 0) {
    sys::futex_wake_all(_seq);
  }
}

void Condvar::wait(Mutex::Guard& guard) noexcept {
  auto* mtx = guard.inner();

  _waiters.fetch_add<Ordering::SeqCst>(1);
  const auto seq = _seq.load<Ordering::SeqCst>();

  mtx->unlock();
  sys::futex_wait(_seq, seq);
  _waiters.fetch_sub<Ordering::SeqCst>(1);
  mtx->lock();
}

auto Condvar::wait_timeout(Mutex::Guard& guard, time::Duration dur) noexcept -> bool {
  auto* mtx = guard.inner();

  _waiters.fetch_add<Ordering::SeqCst>(1);
  const auto seq = _seq.load<Ordering::SeqCst>();

  mtx->unlock();
  sys::futex_wait_timeout(_seq, seq, dur);
  _waiters.fetch_sub<Ordering::SeqCst>(1);
  mtx->lock();

  return _seq.load<Ordering::SeqCst>() != seq;
}

}  // namespace sfc::sync
