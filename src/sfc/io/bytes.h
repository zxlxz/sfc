#pragma once

#include "sfc/io/mod.h"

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

template <trait::tv_copy_ T>
auto IRead::read_raw(this auto&& self) -> Result<T> {
  auto val = T{};
  auto buf = io::bytes_of_mut(val);
  _TRY(self.read_exact(buf));
  return val;
}

template <trait::tv_copy_ T>
auto IWrite::write_raw(this auto&& self, const T& val) -> Result<> {
  auto buf = io::bytes_of(val);
  return self.write_all(buf);
}

}  // namespace sfc::io
