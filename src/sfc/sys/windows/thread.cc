#include <Windows.h>
#undef min
#undef max

#include "sfc/sys/windows/thread.h"

namespace sfc::sys::windows {

struct ThreadData {
  Box<void()> _fun;
};

auto WINAPI thread_callback(void* p) -> DWORD {
  auto data = ptr::cast<ThreadData>(p);
  auto func = mem::move(data->_fun);
  delete data;

  try {
    (func)();
  } catch (...) {
    return 1;
  }

  return 0;
}

auto thread_start(usize stack_size, Box<void()> obj) -> RawThread {
  auto data = new ThreadData{mem::move(obj)};

  const auto handle = ::CreateThread(nullptr, stack_size, &thread_callback, data, 0, nullptr);
  if (handle == nullptr || handle == INVALID_HANDLE_VALUE) {
    delete data;
    return {};
  }

  return handle;
}

auto thread_join(RawThread thrd) -> Result<bool, thread::Error> {
  if (thrd == nullptr) {
    return thread::Error::NotJoinable;
  }

  if (::WaitForSingleObject(thrd, INFINITE) != WAIT_OBJECT_0) {
    return thread::Error::OsError;
  }

  auto status = DWORD{};
  if (::GetExitCodeThread(thrd, &status) == FALSE || ::CloseHandle(thrd) == FALSE) {
    return thread::Error::OsError;
  }
  return status == 0;
}

void thread_detach(RawThread thrd) {
  if (thrd == nullptr) {
    return;
  }
  (void)::CloseHandle(thrd);
}

auto thread_id() -> u32 {
  const auto tid = ::GetCurrentThreadId();
  return u32(tid);
}

auto thread_set_name(const char* name) -> bool {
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

void thread_yield() {
  (void)::SwitchToThread();
}

void thread_sleep(time::Duration dur) {
  struct SleepTimer {
    HANDLE _handle = nullptr;

   public:
    SleepTimer() {
      constexpr DWORD kHighResTimer = 0x00000002;
      _handle = ::CreateWaitableTimerExW(nullptr, nullptr, kHighResTimer, TIMER_ALL_ACCESS);
    }

    ~SleepTimer() {
      if (_handle != nullptr && _handle != INVALID_HANDLE_VALUE) {
        ::CloseHandle(_handle);
      }
    }

   public:
    auto wait(u64 micros) noexcept -> bool {
      if (_handle == nullptr || _handle == INVALID_HANDLE_VALUE) {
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

  const auto micros = dur.as_micros();

  // 1. yield
  if (micros == 0) {
    thread_yield();
    return;
  }

  // 2. short sleep
  if (micros < time::MICROS_PER_SEC) {
    auto timer = SleepTimer{};
    if (timer.wait(micros)) {
      return;
    }
  }

  // 3. long sleep
  const auto millis = (micros + time::MICROS_PER_MILLI - 1) / time::MICROS_PER_MILLI;
  (void)::SleepEx(u32(millis), FALSE);
}

}  // namespace sfc::sys::windows
