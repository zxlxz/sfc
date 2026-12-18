#include "sfc/core/mem.h"
#include "sfc/sys/thread.h"
#include "sfc/thread/join_handle.h"

namespace sfc::thread {

JoinHandle::JoinHandle(Inn inn) noexcept : _inn{inn} {}

JoinHandle::~JoinHandle() noexcept {
  if (_inn._native == RawThread{}) {
    return;
  }

  sys::thread_detach(_inn._native);
}

JoinHandle::JoinHandle(JoinHandle&& other) noexcept : _inn{other._inn} {
  other._inn._native = RawThread{};
}

JoinHandle& JoinHandle::operator=(JoinHandle&& other) noexcept {
  mem::swap(*this, other);
  return *this;
}

auto JoinHandle::join() -> Result<bool, Error> {
  if (_inn._native == RawThread{}) {
    return Error::NotJoinable;
  }

  auto res = sys::thread_join(_inn._native);
  if (res.is_ok()) {
    _inn._native = {};
  }
  return res;
}

auto Builder::spawn_fn(Box<void()> fun) -> Result<JoinHandle, Error> {
  const auto sys_thrd = sys::thread_start(stack_size, mem::move(fun));
  if (sys_thrd == RawThread{}) {
    return Error::OsError;
  }

  return JoinHandle{{sys_thrd}};
}

Scope::Scope() : _handles{List<JoinHandle>::new_()} {}

Scope::~Scope() {
  auto os_err_cnt = 0U;
  for (auto& handle : _handles) {
    if (auto ret = handle.join(); ret.is_err()) {
      auto err = ret.unwrap_err_unchecked();
      os_err_cnt += (err == Error::OsError);
    }
  }
  if (os_err_cnt > 0) {
    panic::panic_fmt({"Scope: failed to join all threads"});
  }
}

auto Scope::spawn_fn(Box<void()> f) -> Result<Unit, Error> {
  auto thrd = _TRY(Builder{}.spawn_fn(mem::move(f)));
  _handles.push(mem::move(thrd));
  return Ok{};
}

}  // namespace sfc::thread
