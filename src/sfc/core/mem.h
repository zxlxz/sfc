#pragma once

#include "sfc/core/trait.h"

namespace sfc::mem {

struct Layout {
  usize size{0};
  usize align{1};

 public:
  template <class T>
  consteval static auto of() noexcept -> Layout {
    return {.size = sizeof(T), .align = alignof(T)};
  }

  template <class T>
  constexpr static auto for_value(const T&) noexcept -> Layout {
    return {.size = sizeof(T), .align = alignof(T)};
  }

  template <class T>
  constexpr static auto array(usize n) noexcept -> Layout {
    return {.size = n * sizeof(T), .align = alignof(T)};
  }

 public:
  constexpr auto operator==(const Layout& other) const -> bool {
    return size == other.size && align == other.align;
  }
};

template <class T>
union MaybeUninit {
  T _0;
  MaybeUninit() noexcept {}
  ~MaybeUninit() noexcept {}
};

template <class T>
inline void drop(T& x) {
  x.~T();
}

template <class T>
inline auto move(T& x) noexcept -> T&& {
  return static_cast<T&&>(x);
}

template <class T>
inline void assign(T& dst, T src) noexcept {
  dst = static_cast<T&&>(src);
}

template <class T>
inline auto replace(T& dst, T src) noexcept -> T {
  auto res = static_cast<T&&>(dst);
  dst = static_cast<T&&>(src);
  return res;
}

template <class T>
inline auto take(T& dst) noexcept -> T {
  auto res = static_cast<T&&>(dst);
  dst = T{};
  return res;
}

// all sfc types are reallocatable via memcpy-based swap
// so we can implement swap using memcpy safely
// usage:
//  - `swap(*this, other)` to impl `T::operator=(T&& other) noexcept`
template <class T>
inline void swap(T& x, T& y) noexcept {
  if (&x == &y) return;
  MaybeUninit<T> z;
  __builtin_memcpy((void*)&z, (void*)&x, sizeof(T));
  __builtin_memcpy((void*)&x, (void*)&y, sizeof(T));
  __builtin_memcpy((void*)&y, (void*)&z, sizeof(T));
}

}  // namespace sfc::mem

namespace sfc {
using mem::Layout;
}
