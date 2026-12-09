#include "sfc/test/test.h"
#include "sfc/core/fmt.h"
#include "sfc/core/ops.h"

namespace sfc::fmt::test {

using string::format;

SFC_TEST(str_) {
  const auto p = "hello";
  sfc::assert_eq(format("{}", p), "hello");
}

SFC_TEST(xarg) {
  struct c32 {
    float x;
    float y;

    void fmt(Formatter& f) const {
      const auto real_spec = f._spec;
      const auto imag_spec = real_spec | ops::tap([&](Spec& s) { s._sign = '+'; });
      f.write_fmt({"{}{}i", real_spec % x, imag_spec % y});
    }
  };

  auto z1 = c32{3.0f, -4.0f};
  sfc::assert_eq(format("{.0f}", z1), "3-4i");
  sfc::assert_eq(format("{.1f}", z1), "3.0-4.0i");
  sfc::assert_eq(format("{+.1f}", z1), "+3.0-4.0i");
}

SFC_TEST(xfmt) {
  auto f = [](auto& f) { f.write_str("hello"); };
  sfc::assert_eq(format("{}", XFmt{f}), "hello");
}

SFC_TEST(list) {
  int a1[] = {1, 2, 3};
  sfc::assert_eq(format("{}", Slice{a1, 0}), "[]");
  sfc::assert_eq(format("{:?}", a1), "[1, 2, 3]");

  int a2[][3] = {{1, 2, 3}, {4, 5, 6}};
  sfc::assert_eq(format("{:?}", a2), "[[1, 2, 3], [4, 5, 6]]");

  char s[] = "abc";
  sfc::assert_eq(format("{}", s), "abc");
}

struct PrettyStruct {
  int a;
  int b[3];

 public:
  void fmt(Formatter& f) const {
    f.debug_struct("PrettyStruct").field("a", a).field("b", b).finish();
  }
};

SFC_TEST(pretty_struct) {
  const auto s = PrettyStruct{42, {1, 2, 3}};
  const auto text =
      "PrettyStruct{\n"
      "  a: 42,\n"
      "  b: [\n"
      "    1,\n"
      "    2,\n"
      "    3,\n"
      "  ],\n"
      "}";
  sfc::assert_eq(format("{#}", s), Str{text});
}

}  // namespace sfc::fmt::test
