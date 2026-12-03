#pragma once

#include "sfc/core.h"
#include "sfc/sync/atomic.h"

namespace sfc::sys::windows {

using AtomicU32 = sync::Atomic<u32>;

void futex_wait(AtomicU32& addr, u32 expected) noexcept;
auto futex_wait_timeout(AtomicU32& addr, u32 expected, time::Duration dur) noexcept -> bool;
void futex_wake_one(AtomicU32& addr) noexcept;
void futex_wake_all(AtomicU32& addr) noexcept;

}  // namespace sfc::sys::windows
