#include "sfc/sys/thread.h"

#include "sfc/thread/thread.h"

namespace sfc::thread {

auto to_str(Error err) noexcept -> Str {
  switch (err) {
    case Error::Success:      return "Success";
    case Error::NotJoinable:  return "NotJoinable";
    case Error::OsError:      return "OsError";
    case Error::RuntimeError: return "RuntimeError";
  }
  return "Unknown";
}

auto current() -> Thread {
  const auto tid = thread::current_id();
  return Thread{tid};
}

auto current_id() -> u32 {
  const auto tid = sys::thread_id();
  return tid;
}

void yield_now() {
  sys::thread_yield();
}

void sleep(time::Duration dur) {
  sys::thread_sleep(dur);
}

void sleep_ms(u32 ms) {
  const auto dur = time::Duration::from_millis(ms);
  sys::thread_sleep(dur);
}

void sleep_until(time::Instant deadline) {
  const auto now = time::Instant::now();
  const auto dur = deadline.duration_since(now);
  sys::thread_sleep(dur);
}
}  // namespace sfc::thread
