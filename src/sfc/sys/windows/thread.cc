#include <Windows.h>
#include <process.h>
#undef min
#undef max

#include "sfc/sys/windows/thread.h"

namespace sfc::sys::windows {

struct ThreadData {
  Box<void()> _fun;
};

class SleepTimer {
  HANDLE _handle = nullptr;

  SleepTimer(HANDLE handle) : _handle(handle) {}

 public:
  SleepTimer(const SleepTimer&) = delete;

  ~SleepTimer() {
    if (_handle == nullptr) return;
    ::CloseHandle(_handle);
  }

  static auto new_() -> SleepTimer {
    // Win10 1803+, missing from older SDKs
    constexpr DWORD kHighResTimer = 0x00000002;
    const auto handle = ::CreateWaitableTimerExW(nullptr, nullptr, kHighResTimer, TIMER_ALL_ACCESS);
    return SleepTimer{handle};
  }

 public:
  auto wait(u64 micros) noexcept -> bool {
    if (!_handle) {
      return false;
    }

    const auto due = LARGE_INTEGER{.QuadPart = -LONGLONG(10 * micros)};
    const auto ret = ::SetWaitableTimer(_handle, &due, 0, nullptr, nullptr, FALSE);
    if (ret == FALSE) {
      return false;
    }

    (void)::WaitForSingleObjectEx(_handle, INFINITE, FALSE);
    return true;
  }
};

auto Thread::_start(void* p) -> unsigned long {
  auto data = ptr::cast<ThreadData>(p);
  auto func = mem::move(data->_fun);
  delete data;
  (func)();
  return 0;
}

auto Thread::new_(usize stack_size, Box<void()> obj) -> Thread {
  auto data = new ThreadData{mem::move(obj)};

  const auto handle = ::CreateThread(nullptr, stack_size, &Thread::_start, data, 0, nullptr);
  if (handle == nullptr || handle == INVALID_HANDLE_VALUE) {
    delete data;
    return {};
  }

  return Thread{handle};
}

void Thread::join() {
  if (_handle == nullptr) {
    return;
  }

  const auto ret = ::WaitForSingleObject(_handle, INFINITE);
  ::CloseHandle(_handle);
  if (ret != WAIT_OBJECT_0) {
    const auto os_errno = ::GetLastError();
    panic::panic_fmt({"Thread::join: WaitForSingleObject failed, err={}", os_errno});
  }
}

void Thread::detach() {
  if (_handle == nullptr) {
    return;
  }
  (void)::CloseHandle(_handle);
}

auto this_thread::id() noexcept -> u32 {
  const auto tid = ::GetCurrentThreadId();
  return u32(tid);
}

auto this_thread::set_name(const char* name) -> bool {
  if (name == nullptr) {
    return true;
  }

  wchar_t wbuf[256];
  auto i = usize{0};
  for (; i < sizeof(wbuf) / sizeof(wbuf[0]) - 1 && name[i] != '\0'; ++i) {
    wbuf[i] = wchar_t(name[i]);
  }
  wbuf[i] = L'\0';

  const auto thrd = ::GetCurrentThread();
  const auto hres = ::SetThreadDescription(thrd, wbuf);
  return SUCCEEDED(hres);
}

void this_thread::yield() {
  (void)::SwitchToThread();
}

void this_thread::sleep(time::Duration dur) noexcept {
  const auto micros = dur.as_micros();

  // 1. yield
  if (micros == 0) {
    this_thread::yield();
    return;
  }

  // 2. short sleep
  if (micros < time::MICROS_PER_SEC) {
    auto timer = SleepTimer::new_();
    if (timer.wait(micros)) {
      return;
    }
  }

  // 3. long sleep
  const auto millis = (micros + time::MICROS_PER_MILLI - 1) / time::MICROS_PER_MILLI;
  (void)::SleepEx(u32(millis), FALSE);
}

}  // namespace sfc::sys::windows
