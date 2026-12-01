#include "sfc/core/slice.h"
#include "sfc/core/io.h"

namespace sfc::slice {

// trait: io::Read
template <>
auto Slice<const u8>::read(Slice<u8> buf) noexcept -> io::Result<usize> {
  const auto amt = _len < buf._len ? _len : buf._len;
  ptr::copy_nonoverlapping(_ptr, buf._ptr, amt);
  _ptr += amt;
  _len -= amt;
  return usize{amt};
}

// trait: io::Read
template <>
auto Slice<u8>::read(Slice<u8> buf) noexcept -> io::Result<usize> {
  if (buf._len == 0) {
    return usize{0};
  }
  const auto amt = _len < buf._len ? _len : buf._len;
  ptr::copy_nonoverlapping(_ptr, buf._ptr, amt);
  _ptr += amt;
  _len -= amt;
  return usize{amt};
}

// trait: io::Write
template <>
auto Slice<u8>::write(Slice<const u8> buf) noexcept -> io::Result<usize> {
  if (buf._len == 0) {
    return usize{0};
  }
  const auto amt = _len < buf._len ? _len : buf._len;
  ptr::copy_nonoverlapping(buf._ptr, _ptr, amt);
  _ptr += amt;
  _len -= amt;
  return usize{amt};
}

template <>
auto Slice<u8>::flush() noexcept -> io::Result<> {
  return result::Ok{};
}

}  // namespace sfc::slice
