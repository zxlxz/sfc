#pragma once

#include "sfc/core/mem.h"

namespace sfc::ptr {

template <class T>
struct Unique {
  T* _ptr = nullptr;

 public:
  Unique(T* ptr = nullptr) noexcept : _ptr{ptr} {}

  Unique(Unique&& other) noexcept : _ptr{other._ptr} { other._ptr = nullptr; }

  Unique& operator=(Unique&& other) noexcept {
    mem::swap(*this, other);
    return *this;
  }

  auto ptr() const noexcept -> T* { return _ptr; }

  auto operator->() const -> const T* { return _ptr; }

  auto operator->() -> T* { return _ptr; }

  auto operator*() const -> const T& { return *_ptr; }

  auto operator*() -> T& { return *_ptr; }

 public:
  // trait: ops::Eq
  auto operator==(const Unique& other) const noexcept -> bool { return _ptr == other._ptr; }
};

template <class T = void>
inline auto null() noexcept -> T* {
  return nullptr;
}

template <class T, class F>
inline auto cast(F* ptr) noexcept -> T* {
  if constexpr (__is_constructible(T*, F*)) {
    return static_cast<T*>(ptr);
  } else {
    return reinterpret_cast<T*>(ptr);
  }
}

template <class T>
inline auto cast_mut(const T* ptr) noexcept -> T* {
  return const_cast<T*>(ptr);
}

template <class T>
inline auto read(const T* src) noexcept -> T {
  union Proxy {
    T val;
    Proxy(const T& src) { __builtin_memcpy((void*)&val, (const void*)&src, sizeof(T)); }
    ~Proxy() { val.~T(); }
  };

  if constexpr (trait::tv_copy_<T>) {
    return *src;
  } else {
    return (T&&)(Proxy{*src}.val);
  }
}

template <class T>
inline void write(T* dst, T val) noexcept {
  __builtin_memcpy((void*)dst, (const void*)&val, sizeof(T));

  // forget(val)
  if constexpr (!trait::tv_copy_<T>) {
    alignas(T) u8 buf[sizeof(T)];
    new (buf) auto{(T&&)val};
  }
}

template <class T>
inline void drop_in_place(T* ptr, usize cnt = 1) noexcept {
  for (auto i = 0UL; i < cnt; ++i) {
    ptr[i].~T();
  }
}

template <class T>
inline void write_bytes(T* dst, u8 val, usize cnt) noexcept {
  if (cnt == 0) return;
  __builtin_memset((void*)dst, val, cnt * sizeof(T));
}

/// all sfc type is memoveable, so we can just copy the bytes
template <class T>
inline void copy(const T* src, T* dst, usize cnt) noexcept {
  if (cnt == 0 || src == dst) return;
  __builtin_memmove((void*)dst, (const void*)src, cnt * sizeof(T));
}

/// all sfc type is memoveable, so we can just copy the bytes
template <class T>
inline void copy_nonoverlapping(const T* src, T* dst, usize cnt) noexcept {
  if (cnt == 0) return;
  __builtin_memcpy((void*)dst, (const void*)src, cnt * sizeof(T));
}

template <class T>
inline void shift_elements_left(T* ptr, usize len, usize offset) noexcept {
  if (len == 0 || offset == 0) return;
  __builtin_memmove((void*)(ptr - offset), (const void*)ptr, len * sizeof(T));
}

template <class T>
inline void shift_elements_right(T* ptr, usize len, usize offset) noexcept {
  if (len == 0 || offset == 0) return;
  __builtin_memmove((void*)(ptr + offset), (const void*)ptr, len * sizeof(T));
}

}  // namespace sfc::ptr
