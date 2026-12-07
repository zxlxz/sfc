#pragma once

#include "sfc/core.h"

namespace sfc::sys::windows {

auto load_library(Str path) -> void*;
void unload_library(void* handle);

auto get_symbol(void* handle, Str name) -> void*;

}  // namespace sfc::sys::windows
