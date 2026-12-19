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
  auto is_joinable() const noexcept -> bool;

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

// Captured references must remain valid until their threads finish.
class Scope {
  List<JoinHandle> _handles;

 public:
  explicit Scope();

  // Joins remaining threads; terminates the process if join reports an error.
  ~Scope() noexcept;

  Scope(const Scope&) = delete;
  Scope& operator=(const Scope&) = delete;

 public:
  // spawn a thread, and add its join handle to the scope
  auto spawn(auto f) -> Result<Unit, Error> {
    auto box_fn = Box<void()>::new_(mem::move(f));
    return this->spawn_fn(mem::move(box_fn));
  }

  auto spawn_fn(Box<void()> f) -> Result<Unit, Error>;

  // Attempts to join all threads.
  // call `thread.join()->Result<bool, Error>` for each thread.
  //  - RuntimeError reports a thread.join return Ok{false}
  //  - OsError reports a thread.join return Err
  // if returns RunTimeError, should retry joining the failed threads later.
  auto join() noexcept -> Result<Unit, Error>;
};

auto spawn(auto f) -> Result<JoinHandle, Error> {
  return Builder{}.spawn(mem::move(f));
}

}  // namespace sfc::thread
