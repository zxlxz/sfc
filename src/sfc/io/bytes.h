#pragma once

#include "sfc/core.h"

namespace sfc::io {

template <trait::tv_copy_ T>
auto bytes_of(const T& val) noexcept -> Slice<const u8> {
  return Slice{ptr::cast<const u8>(&val), sizeof(val)};
}

template <trait::tv_copy_ T>
auto bytes_of_mut(T& val) noexcept -> Slice<u8> {
  return Slice{ptr::cast<u8>(&val), sizeof(val)};
}

template <trait::tv_copy_ T>
auto cast_bytes(Slice<const T> v) noexcept -> Slice<const u8> {
  return Slice{ptr::cast<const u8>(v._ptr), v._len * sizeof(T)};
}

template <trait::tv_copy_ T>
auto cast_bytes_mut(Slice<T> v) noexcept -> Slice<u8> {
  return Slice{ptr::cast<u8>(v._ptr), v._len * sizeof(T)};
}

}  // namespace sfc::io
