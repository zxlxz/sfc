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

auto JoinHandle::is_joinable() const noexcept -> bool {
  return _inn._native != RawThread{};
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

Scope::~Scope() noexcept {
  const auto err = this->join().err();
  if (err) {
    panic::panic_fmt({"Scope join failed with error: {}", *err});
  }
}

auto Scope::join() noexcept -> Result<Unit, Error> {
  auto failed_cnt = usize{0U};
  auto last_err = Error::Success;

  for (auto& handle : _handles) {
    if (!handle.is_joinable()) {
      continue;
    }
    auto ret = handle.join();
    if (ret.is_ok()) {
      failed_cnt += ret.unwrap_unchecked() ? 0 : 1;
    } else if (ret.is_err()) {
      last_err = ret.unwrap_err_unchecked();
    }
  }

  _handles.retain([](auto& handle) { return handle.is_joinable(); });

  if (failed_cnt != 0) {
    return Error::RuntimeError;
  }

  if (last_err != Error::Success) {
    return last_err;
  }

  return Ok{};
}

auto Scope::spawn_fn(Box<void()> f) -> Result<Unit, Error> {
  _handles.reserve(1);
  auto thrd = _TRY(Builder{}.spawn_fn(mem::move(f)));
  _handles.push(mem::move(thrd));
  return Ok{};
}

}  // namespace sfc::thread
