#include <unistd.h>
#include <pthread.h>

#ifdef __linux__
#include <sys/syscall.h>
#endif

#include "sfc/sys/posix/thread.h"

namespace sfc::sys::posix {

struct ThreadData {
  Box<void()> _fun;
};

struct ThreadAttr {
  pthread_attr_t _inn;

 public:
  ThreadAttr() {
    ::pthread_attr_init(&_inn);
  }

  ~ThreadAttr() {
    ::pthread_attr_destroy(&_inn);
  }

 public:
  auto set_stack_size(usize stack_size) -> bool {
    if (stack_size == 0) {
      return true;
    }

    const auto ret = ::pthread_attr_setstacksize(&_inn, stack_size);
    return ret == 0;
  }
};

auto thread_callback(void* p) -> void* {
  const auto kFuncFailed = (void*)1;

  auto data = ptr::cast<ThreadData>(p);
  auto func = mem::move(data->_fun);
  delete data;
  try {
    (func)();
  } catch (...) {
    return kFuncFailed;
  }

  return nullptr;
}

auto thread_join(RawThread thrd) -> Result<bool, thread::Error> {
  if (thrd == 0) {
    return thread::Error::NotJoinable;
  }

  void* thread_ret = nullptr;
  if (::pthread_join(thrd, &thread_ret) != 0) {
    return thread::Error::OsError;
  }
  return thread_ret == nullptr;
}

void thread_detach(RawThread thrd) {
  if (thrd == 0) {
    return;
  }

  // just detach, don't change thrd, the caller should handle it
  if (auto err = ::pthread_detach(thrd); err != 0) {
    panic::panic_fmt({"thread_detach: pthread_detach failed, err={}", err});
  }
}

auto thread_start(usize stack_size, Box<void()> obj) -> RawThread {
  auto attr = ThreadAttr{};
  if (!attr.set_stack_size(stack_size)) {
    return RawThread{};
  }

  auto data = new ThreadData{mem::move(obj)};

  auto thr = pthread_t{};
  const auto err = ::pthread_create(&thr, &attr._inn, &thread_callback, data);
  if (err != 0) {
    delete data;
  }
  return thr;
}

auto thread_id() -> u32 {
#ifdef __APPLE__
  auto tid = uint64_t{0};
  ::pthread_threadid_np(nullptr, &tid);
#else
  const auto tid = ::syscall(SYS_gettid);
#endif
  return u32(tid);
}

auto thread_set_name(const char* name) -> bool {
#ifdef __APPLE__
  const auto err = ::pthread_setname_np(name);
#else
  const auto thr = ::pthread_self();
  const auto err = ::pthread_setname_np(thr, name);
#endif
  return err == 0;
}

void thread_yield() {
  ::sched_yield();
}

void thread_sleep(time::Duration dur) {
  if (dur._nanos <= time::NANOS_PER_MILLI) {
    ::sched_yield();
    return;
  }

  const auto ts = ::timespec{
      .tv_sec = time_t(dur.as_secs()),
      .tv_nsec = long{dur.subsec_nanos()},
  };

  (void)::nanosleep(&ts, nullptr);
}

}  // namespace sfc::sys::posix
