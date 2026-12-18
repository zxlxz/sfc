#pragma once

#include "sfc/alloc.h"
#include "sfc/thread/thread.h"

namespace sfc::thread {

class JoinHandle {
  friend struct Builder;
  struct Inn {
    RawThread _native;
  };
  Inn _inn;

 public:
  explicit JoinHandle(Inn inn) noexcept;
  ~JoinHandle() noexcept;

  JoinHandle(JoinHandle&& other) noexcept;
  JoinHandle& operator=(JoinHandle&& other) noexcept;

 public:
  // returns:
  //   Ok(true):  if the thread function completes normally
  //   Ok(false): if it throws or panics
  auto join() -> Result<bool, Error>;
};

struct Builder {
  usize stack_size = 0;

 public:
  auto spawn_fn(Box<void()>) -> Result<JoinHandle, Error>;

  auto spawn(auto f) -> Result<JoinHandle, Error> {
    auto box_fn = Box<void()>::new_(mem::move(f));
    return this->spawn_fn(mem::move(box_fn));
  }
};

class Scope {
  List<JoinHandle> _handles;

 public:
  Scope();
  ~Scope();
  Scope(const Scope&) = delete;
  Scope& operator=(const Scope&) = delete;

 public:
  auto spawn_fn(Box<void()> f) -> Result<Unit, Error>;

  auto spawn(auto f) -> Result<Unit, Error> {
    auto box_fn = Box<void()>::new_(mem::move(f));
    return this->spawn_fn(mem::move(box_fn));
  }
};

auto spawn(auto f) -> Result<JoinHandle, Error> {
  return Builder{}.spawn(mem::move(f));
}

}  // namespace sfc::thread
