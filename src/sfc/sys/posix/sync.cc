#include <errno.h>
#include <time.h>
#include <unistd.h>

#ifdef __linux__
#include <linux/futex.h>
#include <sys/syscall.h>
#endif

#if defined(__APPLE__)
extern "C" {
int __ulock_wait2(uint32_t op, void* addr, uint64_t val, uint64_t timeout_ns, uint64_t val2);
int __ulock_wake(uint32_t op, void* addr, uint64_t wake_val);
}
#endif

#include "sfc/sys/posix/sync.h"

namespace sfc::sys::posix {

using timespec_t = struct ::timespec;

#if defined(__APPLE__)
constexpr u32 UL_COMPARE_AND_WAIT = 1;
constexpr u32 ULF_WAKE_ALL = 0x00000100;
constexpr u32 ULF_NO_ERRNO = 0x01000000;
#endif

namespace detail {

auto futex_time_now() noexcept -> u64 {
#ifdef __APPLE__
  const auto nsec = ::clock_gettime_nsec_np(CLOCK_UPTIME_RAW);
#else
  auto ts = timespec_t{};
  (void)::clock_gettime(CLOCK_MONOTONIC, &ts);
  const auto nsec = u64(ts.tv_sec) * time::NANOS_PER_SEC + u64(ts.tv_nsec);
#endif
  return nsec;
}

auto futex_try_wait(AtomicU32& addr, u32 expected, u64 nsec) noexcept -> int {
#ifdef __APPLE__
  constexpr int op = UL_COMPARE_AND_WAIT | ULF_NO_ERRNO;
  const auto ret = ::__ulock_wait2(op, &addr._val, expected, nsec, 0);
  return ret >= 0 ? 0 : -ret;
#else
  constexpr int op = FUTEX_WAIT_PRIVATE;
  const auto ts = timespec_t{.tv_sec = time_t(nsec / time::NANOS_PER_SEC),
                             .tv_nsec = long(nsec % time::NANOS_PER_SEC)};
  const auto* ts_ptr = nsec > 0 ? &ts : nullptr;

  const auto ret = ::syscall(SYS_futex, &addr._val, op, expected, ts_ptr, nullptr, 0UL);
  return ret == 0 ? 0 : errno;
#endif
}

void futex_wake(AtomicU32& addr, bool all = false) noexcept {
#ifdef __APPLE__
  const u32 op = UL_COMPARE_AND_WAIT | ULF_NO_ERRNO | (all ? ULF_WAKE_ALL : 0);
  (void)::__ulock_wake(op, &addr._val, 0);
#else
  constexpr int op = FUTEX_WAKE_PRIVATE;
  const int cnt = all ? num::max_value<i32>() : 1;
  (void)::syscall(SYS_futex, &addr._val, op, cnt, nullptr, nullptr, 0UL);
#endif
}

}  // namespace detail

void futex_wait(AtomicU32& addr, u32 expected) noexcept {
  while (addr.load<sync::Ordering::Relaxed>() == expected) {
    (void)detail::futex_try_wait(addr, expected, 0);
  }
}

auto futex_wait_timeout(AtomicU32& addr, u32 expected, time::Duration dur) noexcept -> bool {
  if (addr.load<sync::Ordering::Relaxed>() != expected) {
    return true;
  }

  if (dur.as_nanos() == 0) {
    return false;
  }

  const u64 time_start = detail::futex_time_now();
  const u64 time_end = num::saturating_add(time_start, dur.as_nanos());

  while (addr.load<sync::Ordering::Relaxed>() == expected) {
    const u64 time_current = detail::futex_time_now();
    if (time_current >= time_end) {
      return false;
    }

    const int err = detail::futex_try_wait(addr, expected, time_end - time_current);
    if (err == ETIMEDOUT) {
      return false;
    }
  }
  return true;
}

void futex_wake_one(AtomicU32& val) noexcept {
  detail::futex_wake(val, false);
}

void futex_wake_all(AtomicU32& addr) noexcept {
  detail::futex_wake(addr, true);
}

}  // namespace sfc::sys::posix
