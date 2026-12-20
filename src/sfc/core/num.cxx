#include "sfc/test.h"

namespace sfc::num {

SFC_TEST(max_value) {
  static_assert(num::max_value<u8>() == 0xFFU);
  static_assert(num::max_value<u16>() == 0xFFFFU);
  static_assert(num::max_value<u32>() == 0xFFFFFFFFU);
  static_assert(num::max_value<u64>() == 0xFFFFFFFFFFFFFFFFU);

  static_assert(num::max_value<i8>() == 0x7F);
  static_assert(num::max_value<i16>() == 0x7FFF);
  static_assert(num::max_value<i32>() == 0x7FFFFFFF);
  static_assert(num::max_value<i64>() == 0x7FFFFFFFFFFFFFFF);
}

SFC_TEST(min_value) {
  static_assert(num::min_value<u8>() == 0);
  static_assert(num::min_value<u16>() == 0);
  static_assert(num::min_value<u32>() == 0);
  static_assert(num::min_value<u64>() == 0);

  static_assert(num::min_value<i8>() == -0x80);
  static_assert(num::min_value<i16>() == -0x8000);
  static_assert(num::min_value<i32>() + num::max_value<i32>() == -1);
  static_assert(num::min_value<i64>() + num::max_value<i64>() == -1);
}

SFC_TEST(cast_signed) {
  static_assert(num::cast_signed(0U) == 0);
  static_assert(num::cast_signed(1U) == 1);
  static_assert(num::cast_signed(num::max_value<u32>()) == -1);
}

SFC_TEST(cast_unsigned) {
  static_assert(num::cast_unsigned(0) == 0U);
  static_assert(num::cast_unsigned(1) == 1U);
  static_assert(num::cast_unsigned(-1) == num::max_value<u32>());
}

SFC_TEST(unsigned_abs) {
  static_assert(num::unsigned_abs(0) == 0);
  static_assert(num::unsigned_abs(42) == 42);
  static_assert(num::unsigned_abs(-42) == 42);
  static_assert(num::unsigned_abs(I32::MIN) == 2147483648U);
}

SFC_TEST(saturating_cast) {
  // u32->u8
  static_assert(num::saturating_cast<u8>(0U) == 0U);
  static_assert(num::saturating_cast<u8>(255U) == 255U);
  static_assert(num::saturating_cast<u8>(256U) == 255U);

  // i32->i8
  static_assert(num::saturating_cast<i8>(0) == 0);
  static_assert(num::saturating_cast<i8>(127) == 127);
  static_assert(num::saturating_cast<i8>(128) == 127);
  static_assert(num::saturating_cast<i8>(-128) == -128);
  static_assert(num::saturating_cast<i8>(-129) == -128);
}

SFC_TEST(saturating_add) {
  static_assert(num::saturating_add(1U, 2U) == 3U);
  static_assert(num::saturating_add(U32::MAX, 1U) == U32::MAX);
}

SFC_TEST(saturating_sub) {
  static_assert(num::saturating_sub(1U, 2U) == 0);
  static_assert(num::saturating_sub(2U, 1U) == 1);
  static_assert(num::saturating_sub(U32::MIN, 1U) == 0);
  static_assert(num::saturating_sub(U32::MAX, 1U) == U32::MAX - 1);
}

SFC_TEST(fabs) {
  test::assert_flt_eq(num::fabs(1.0), 1.0);
  test::assert_flt_eq(num::fabs(-1.0), 1.0);
  test::assert_flt_eq(num::fabs(0.0), 0.0);
  test::assert_flt_eq(num::fabs(-0.0), 0.0);
}

SFC_TEST(ceil) {
  test::assert_flt_eq(num::ceil(1.0), 1.0);
  test::assert_flt_eq(num::ceil(1.5), 2.0);
  test::assert_flt_eq(num::ceil(-1.5), -1.0);
  test::assert_flt_eq(num::ceil(0.0), 0.0);
  test::assert_flt_eq(num::ceil(-0.0), 0.0);
}

SFC_TEST(floor) {
  test::assert_flt_eq(num::floor(1.0), 1.0);
  test::assert_flt_eq(num::floor(1.5), 1.0);
  test::assert_flt_eq(num::floor(-1.5), -2.0);
  test::assert_flt_eq(num::floor(0.0), 0.0);
  test::assert_flt_eq(num::floor(-0.0), 0.0);
}

SFC_TEST(fmin) {
  test::assert_flt_eq(num::fmin(1.0, 2.0), 1.0);
  test::assert_flt_eq(num::fmin(2.0, 1.0), 1.0);
  test::assert_flt_eq(num::fmin(-1.0, 1.0), -1.0);
  test::assert_flt_eq(num::fmin(0.0, -0.0), -0.0);
}

SFC_TEST(fmax) {
  test::assert_flt_eq(num::fmax(1.0, 2.0), 2.0);
  test::assert_flt_eq(num::fmax(2.0, 1.0), 2.0);
  test::assert_flt_eq(num::fmax(-1.0, 1.0), 1.0);
  test::assert_flt_eq(num::fmax(0.0, -0.0), 0.0);
}

}  // namespace sfc::num
