#include "sfc/core/slice.h"
#include "sfc/core/io.h"

namespace sfc::slice {

// trait: io::Read
template <class T>
auto Slice<const T>::read(Slice<u8> buf) noexcept -> io::Result<usize> requires(trait::same_<T, u8>) {
  const auto amt = _len < buf._len ? _len : buf._len;
  ptr::copy_nonoverlapping(_ptr, buf._ptr, amt);
  _ptr += amt;
  _len -= amt;
  return usize{amt};
}

// trait: io::Read
template <class T>
auto Slice<T>::read(Slice<u8> buf) noexcept -> io::Result<usize> requires(trait::same_<T, u8>) {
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
template <class T>
auto Slice<T>::write(Slice<const u8> buf) noexcept -> io::Result<usize> requires(trait::same_<T, u8>) {
  if (buf._len == 0) {
    return usize{0};
  }
  const auto amt = _len < buf._len ? _len : buf._len;
  ptr::copy_nonoverlapping(buf._ptr, _ptr, amt);
  _ptr += amt;
  _len -= amt;
  return usize{amt};
}

template <class T>
auto Slice<T>::flush() noexcept -> io::Result<> requires(trait::same_<T, u8>) {
  return result::Ok{};
}

template auto Slice<const u8>::read(Slice<u8>) noexcept -> io::Result<usize>;
template auto Slice<u8>::read(Slice<u8>) noexcept -> io::Result<usize>;
template auto Slice<u8>::write(Slice<const u8>) noexcept -> io::Result<usize>;
template auto Slice<u8>::flush() noexcept -> io::Result<>;

}  // namespace sfc::slice
