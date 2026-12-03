#include <Windows.h>
#pragma comment(lib, "synchronization.lib")
#undef min
#undef max

#include "sfc/sys/windows/sync.h"

namespace sfc::sys::windows {

auto futex_try_wait(AtomicU32& addr, u32 expected, u32 ms) noexcept -> bool {
  const auto ret = ::WaitOnAddress(&addr, &expected, sizeof(u32), ms);
  return ret != WAIT_TIMEOUT;
}

void futex_wait(AtomicU32& addr, u32 expected) noexcept {
  (void)futex_try_wait(addr, expected, INFINITE);
}

auto futex_wait_timeout(AtomicU32& addr, u32 expected, time::Duration dur) noexcept -> bool {
  const auto dur_ms = num::saturating_cast<u32>(dur.as_millis());
  return futex_try_wait(addr, expected, dur_ms);
}

void futex_wake_one(AtomicU32& addr) noexcept {
  ::WakeByAddressSingle(&addr);
}

void futex_wake_all(AtomicU32& addr) noexcept {
  ::WakeByAddressAll(&addr);
}

}  // namespace sfc::sys::windows
