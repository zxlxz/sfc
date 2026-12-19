#pragma once

#include "sfc/time.h"

struct _opaque_pthread_t;

namespace sfc::thread {

#ifdef _WIN32
using RawThread = void*;
#elif defined(__APPLE__)
using RawThread = struct _opaque_pthread_t*;
#else
using RawThread = unsigned long;
#endif

enum class Error {
  Success,
  NotJoinable,
  OsError,
  RuntimeError,
};
auto to_str(Error) noexcept -> Str;

struct Thread {
  u32 id;
};

auto current() -> Thread;
auto current_id() -> u32;

void yield_now();

void sleep(time::Duration dur);
void sleep_ms(u32 ms);
void sleep_until(time::Instant deadline);

}  // namespace sfc::thread
