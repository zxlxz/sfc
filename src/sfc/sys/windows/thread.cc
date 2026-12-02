#include <Windows.h>
#include <process.h>
#undef min
#undef max

#include "sfc/sys/windows/thread.h"

namespace sfc::sys::windows {

struct ThreadData {
  Box<void()> _fun;
};

auto thread_start(void* p) -> DWORD {
  auto data = ptr::cast<ThreadData>(p);
  auto func = mem::move(data->_fun);
  delete data;
  (func)();
  return 0;
}

auto Thread::new_(usize stack_size, Box<void()> obj) -> Thread {
  auto data = new ThreadData{mem::move(obj)};

  const auto handle = ::CreateThread(nullptr, stack_size, &thread_start, data, 0, nullptr);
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
  const auto ms = dur.as_millis();
  if (ms == 0) {
    ::SwitchToThread();
    return;
  }

  const auto ms_u32 = num::saturating_cast<u32>(ms);
  ::Sleep(ms_u32);
}

}  // namespace sfc::sys::windows
