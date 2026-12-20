#include "sfc/test.h"

namespace sfc::fmt {

using string::format;

SFC_TEST(fmts) {
  constexpr auto empty = Fmts{""};
  static_assert(empty._str_len == 0 && empty._seg_cnt == 0);

  constexpr auto literal = Fmts{"abc"};
  static_assert(literal._str_len == 3 && literal._seg_cnt == 0);

  constexpr auto mixed = Fmts{"a{:04}b{:.2f}c"};
  static_assert(mixed._str_len == 14 && mixed._seg_cnt == 2);
  static_assert(mixed._segs[0].start == 1 && mixed._segs[0].end == 5);
  static_assert(mixed._segs[1].start == 7 && mixed._segs[1].end == 12);
  static_assert(mixed._segs[0].spec._fill == '0' && mixed._segs[0].spec._width == 4);
  static_assert(mixed._segs[1].spec._precision == 2 && mixed._segs[1].spec._type == 'f');

  constexpr auto adjacent = Fmts{"{}{}"};
  static_assert(adjacent._seg_cnt == 2);
  static_assert(adjacent._segs[0].start == 0 && adjacent._segs[0].end == 1);
  static_assert(adjacent._segs[1].start == 2 && adjacent._segs[1].end == 3);
}

SFC_TEST(str) {
  test::assert_eq(format("[{:5}]", "x"), "[x    ]");
  test::assert_eq(format("[{:<5}]", "x"), "[x    ]");
  test::assert_eq(format("[{:^5}]", "x"), "[  x  ]");
  test::assert_eq(format("[{:>5}]", "x"), "[    x]");
}

SFC_TEST(num_sign) {
  test::assert_eq(format("{d}", 0), "0");
  test::assert_eq(format("{+d}", 0), "+0");
  test::assert_eq(format("{-d}", 0), " 0");

  test::assert_eq(format("{+}", 5), "+5");
  test::assert_eq(format("{-}", 5), " 5");

  test::assert_eq(format("{+}", -5), "-5");
  test::assert_eq(format("{-}", -5), "-5");
}

SFC_TEST(num_fill) {
  test::assert_eq(format("{3}", +5), "  5");
  test::assert_eq(format("{3}", -5), "  -5");

  test::assert_eq(format("{03}", +5), "005");
  test::assert_eq(format("{03}", -5), "-005");
}

SFC_TEST(num_alt) {
  test::assert_eq(format("{#x}", 5), "0x5");
  test::assert_eq(format("{#X}", 5), "0X5");
  test::assert_eq(format("{#b}", 5), "0b101");
  test::assert_eq(format("{#o}", 5), "05");

  test::assert_eq(format("{#2x}", 5), "0x05");
  test::assert_eq(format("{#2X}", 5), "0X05");
  test::assert_eq(format("{#3b}", 5), "0b101");
  test::assert_eq(format("{#3o}", 5), "0005");
}

SFC_TEST(num_align) {
  test::assert_eq(format("{>5d}", 42), "   42");
  test::assert_eq(format("{<5d}", 42), "42   ");
  test::assert_eq(format("{^5d}", 42), " 42  ");
  test::assert_eq(format("{=5d}", 42), "   42");

  test::assert_eq(format("{>4d}", -42), "  -42");
  test::assert_eq(format("{<4d}", -42), "-42  ");
  test::assert_eq(format("{^4d}", -42), " -42 ");
  test::assert_eq(format("{=4d}", -42), "-  42");
}

SFC_TEST(bool) {
  test::assert_eq(format("{}", true), "true");
  test::assert_eq(format("{}", false), "false");
}

SFC_TEST(char) {
  test::assert_eq(format("{}", 'a'), "a");
  test::assert_eq(format("{}", 'Z'), "Z");
}

SFC_TEST(ptr) {
  const void* p = nullptr;
  test::assert_eq(format("{}", p), "0x000000000000");
}

SFC_TEST(uint) {
  test::assert_eq(format("{}", 0U), "0");
  test::assert_eq(format("{}", 42U), "42");
  test::assert_eq(format("{}", 255U), "255");

  // max
  test::assert_eq(format("{}", u32{0xFFFFFFFFU}), "4294967295");
  test::assert_eq(format("{}", u64{0xFFFFFFFFFFFFFFFFULL}), "18446744073709551615");

  // hex
  test::assert_eq(format("{x}", 255U), "ff");
  test::assert_eq(format("{X}", 255U), "FF");

  // binary
  test::assert_eq(format("{b}", 5U), "101");
  test::assert_eq(format("{B}", 5U), "101");

  // octal
  test::assert_eq(format("{o}", 8U), "10");
  test::assert_eq(format("{O}", 8U), "10");
}

SFC_TEST(sint) {
  test::assert_eq(format("{}", 0), "0");
  test::assert_eq(format("{}", 42), "42");
  test::assert_eq(format("{}", -42), "-42");

  // min
  test::assert_eq(format("{}", num::min_value<i32>()), "-2147483648");
  test::assert_eq(format("{}", num::min_value<i64>()), "-9223372036854775808");

  // hex
  test::assert_eq(format("{x}", 255), "ff");
  test::assert_eq(format("{x}", -255), "-ff");

  // binary
  test::assert_eq(format("{b}", 5), "101");

  // octal
  test::assert_eq(format("{o}", 8), "10");
}

SFC_TEST(flt) {
  // f32 with default precision (4)
  test::assert_eq(format("{}", 1.0F), "1.0000");
  test::assert_eq(format("{}", 3.14159F), "3.1416");
  test::assert_eq(format("{}", -2.5F), "-2.5000");

  // f64 with default precision (6)
  test::assert_eq(format("{}", 1.0), "1.000000");
  test::assert_eq(format("{}", 3.14159), "3.141590");
  test::assert_eq(format("{}", -2.5), "-2.500000");

  // edge
  test::assert_eq(format("{.4}", 0.99994), "0.9999");
  test::assert_eq(format("{.4}", 0.99995), "1.0000");

  // precision
  test::assert_eq(format("{.2}", 3.14159), "3.14");
  test::assert_eq(format("{.0}", 3.14159), "3");
}

SFC_TEST(exp) {
  test::assert_eq(format("{e}", 1.0f), "1.0000e+00");
  test::assert_eq(format("{E}", 1.0f), "1.0000E+00");

  test::assert_eq(format("{e}", 1000.0f), "1.0000e+03");
  test::assert_eq(format("{e}", 0.001f), "1.0000e-03");

  test::assert_eq(format("{.2e}", 1234.5f), "1.23e+03");
  test::assert_eq(format("{.2e}", -1234.5f), "-1.23e+03");

  // edge
  test::assert_eq(format("{.3e}", 0.99994), "9.999e-01");
  test::assert_eq(format("{.3e}", 0.99995), "1.000e+00");
}

SFC_TEST(flt_nan) {
  test::assert_eq(format("{}", +__builtin_nan("")), "NaN");
  test::assert_eq(format("{}", -__builtin_nan("")), "NaN");

  test::assert_eq(format("{e}", +__builtin_nan("")), "NaN");
  test::assert_eq(format("{e}", -__builtin_nan("")), "NaN");
}

SFC_TEST(flt_inf) {
  static constexpr auto posinf = __builtin_bit_cast(f64, 0x7FF0000000000000);
  static constexpr auto neginf = __builtin_bit_cast(f64, 0xFFF0000000000000);

  test::assert_eq(format("{}", posinf), "inf");
  test::assert_eq(format("{}", neginf), "-inf");

  test::assert_eq(format("{e}", posinf), "inf");
  test::assert_eq(format("{e}", neginf), "-inf");
}

enum class E1 { A, B };
auto to_str(E1 val) -> Str {
  switch (val) {
    case E1::A: return "A";
    case E1::B: return "B";
    default:    return "Unknown";
  }
}
SFC_TEST(enum) {
  test::assert_eq(format("{}", E1::A), "A");
  test::assert_eq(format("{}", E1::B), "B");
}

}
