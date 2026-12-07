#include "sfc/ffi/library.h"
#include "sfc/sys/ffi.h"

namespace sfc::ffi {

Library::Library(Inn inn) noexcept : _inn{inn} {}

Library::~Library() {
  if (_inn._handle == nullptr) {
    return;
  }
  sys::unload_library(_inn._handle);
}

Library::Library(Library&& other) noexcept : _inn{mem::take(other._inn)} {}

auto Library::operator=(Library&& other) noexcept -> Library& {
  mem::swap(*this, other);
  return *this;
}

auto Library::load(Str path) -> Option<Library> {
  if (path.is_empty()) {
    return {};
  }

  const auto handle = sys::load_library(path);
  if (handle == nullptr) {
    return {};
  }

  return Library{Inn{handle}};
}

auto Library::get_symbol(Str name) const -> void* {
  const auto symbol = sys::get_symbol(_inn._handle, name);
  return (void*)symbol;
}

}  // namespace sfc::ffi
