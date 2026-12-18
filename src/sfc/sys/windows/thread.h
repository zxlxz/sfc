#pragma once

#include "sfc/alloc/boxed.h"
#include "sfc/thread/thread.h"

namespace sfc::sys::windows {

using RawThread = void*;

auto thread_start(usize stack_size, Box<void()> f) -> RawThread;
auto thread_join(RawThread thrd) -> Result<bool, thread::Error>;
void thread_detach(RawThread thrd);

auto thread_id()  -> u32;
auto thread_set_name(const char* name) -> bool;
void thread_yield();
void thread_sleep(time::Duration dur) ;

}  // namespace sfc::sys::windows
