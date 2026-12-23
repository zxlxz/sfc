#pragma once

#include "sfc/core/trait.h"

namespace sfc::num {

template <u32 N>
struct SInt;

template <u32 N>
struct UInt;

using I8 = SInt<8>;
using I16 = SInt<16>;
using I32 = SInt<32>;
using I64 = SInt<64>;

using U8 = UInt<8>;
using U16 = UInt<16>;
using U32 = UInt<32>;
using U64 = UInt<64>;

template <>
struct SInt<8> {
  using Type = i8;
  static constexpr Type MAX = 0x7F;
  static constexpr Type MIN = -0x80;
};

template <>
struct SInt<16> {
  using Type = i16;
  static constexpr Type MAX = 0x7FFF;
  static constexpr Type MIN = ~MAX;
};

template <>
struct SInt<32> {
  using Type = i32;
  static constexpr Type MAX = 0x7FFFFFFF;
  static constexpr Type MIN = ~MAX;
};

template <>
struct SInt<64> {
  using Type = i64;
  static constexpr Type MAX = 0x7FFFFFFFFFFFFFFF;
  static constexpr Type MIN = ~MAX;
};

template <>
struct UInt<8> {
  using Type = u8;
  static constexpr Type MAX = 0xFF;
  static constexpr Type MIN = 0;
};

template <>
struct UInt<16> {
  using Type = u16;
  static constexpr Type MAX = 0xFFFF;
  static constexpr Type MIN = 0;
};

template <>
struct UInt<32> {
  using Type = u32;
  static constexpr Type MAX = 0xFFFFFFFF;
  static constexpr Type MIN = 0;
};

template <>
struct UInt<64> {
  using Type = u64;
  static constexpr Type MAX = 0xFFFFFFFFFFFFFFFF;
  static constexpr Type MIN = 0;
};

template <trait::int_ T>
constexpr auto max_value() -> T {
  if constexpr (trait::uint_<T>) return UInt<sizeof(T) * 8>::MAX;
  if constexpr (trait::sint_<T>) return SInt<sizeof(T) * 8>::MAX;
}

template <trait::int_ T>
constexpr auto min_value() -> T {
  if constexpr (trait::uint_<T>) return UInt<sizeof(T) * 8>::MIN;
  if constexpr (trait::sint_<T>) return SInt<sizeof(T) * 8>::MIN;
}

template <trait::uint_ U>
constexpr auto cast_signed(U x) {
  using I = num::SInt<sizeof(U) * 8>::Type;
  return (I)x;
}

template <trait::sint_ I>
constexpr auto cast_unsigned(I x) {
  using U = num::UInt<sizeof(I) * 8>::Type;
  return (U)x;
}

template <trait::sint_ I>
constexpr auto unsigned_abs(I x) {
  using U = num::UInt<sizeof(I) * 8>::Type;
  return x >= 0 ? (U)x : U(0 - (U)x);
}

template <trait::int_ T, trait::int_ F>
constexpr auto saturating_cast(F x) -> T {
  static_assert(trait::uint_<T> == trait::uint_<F>);  // same signedness
  constexpr T kMax = num::max_value<T>();
  constexpr T kMin = num::min_value<T>();
  return x > kMax ? kMax : x < kMin ? kMin : T(x);
}

template <trait::uint_ U>
constexpr auto saturating_add(U a, U b) -> U {
  constexpr U kMax = num::max_value<U>();
  return kMax - a < b ? kMax : a + b;
}

template <trait::uint_ U>
constexpr auto saturating_sub(U a, U b) -> U {
  return a < b ? U{0} : a - b;
}

template <trait::uint_ U>
constexpr auto saturating_mul(U a, U b) -> U {
  constexpr U kMax = num::max_value<U>();
  return a == 0 || b == 0 ? U{0} : a > kMax / b ? kMax : a * b;
}

template <trait::flt_ T>
auto fabs(T val) -> T {
  if constexpr (trait::same_<T, f64>) return __builtin_fabs(val);
  if constexpr (trait::same_<T, f32>) return __builtin_fabsf(val);
}

template <trait::flt_ T>
auto ceil(T val) -> T {
  if constexpr (trait::same_<T, f64>) return __builtin_ceil(val);
  if constexpr (trait::same_<T, f32>) return __builtin_ceilf(val);
}

template <trait::flt_ T>
auto floor(T val) -> T {
  if constexpr (trait::same_<T, f64>) return __builtin_floor(val);
  if constexpr (trait::same_<T, f32>) return __builtin_floorf(val);
}

template <trait::flt_ T>
auto fmin(T a, T b) -> T {
  if constexpr (trait::same_<T, f64>) return __builtin_fmin(a, b);
  if constexpr (trait::same_<T, f32>) return __builtin_fminf(a, b);
}

template <trait::flt_ T>
auto fmax(T a, T b) -> T {
  if constexpr (trait::same_<T, f64>) return __builtin_fmax(a, b);
  if constexpr (trait::same_<T, f32>) return __builtin_fmaxf(a, b);
}

}  // namespace sfc::num
