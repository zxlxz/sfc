#include "sfc/test.h"
#include "sfc/core/fmt.h"
#include "sfc/core/ops.h"

namespace sfc::fmt {

using string::format;

SFC_TEST(str_) {
  const auto p = "hello";
  test::assert_eq(format("{}", p), "hello");
}

SFC_TEST(format_segments) {
  test::assert_eq(format("literal {"), "literal {");
  test::assert_eq(format("left {:04} / {} tail {", 7, 8), "left 0007 / 8 tail {");
  test::assert_eq(format("{}{}", 7, 8), "78");
}

SFC_TEST(list) {
  int a1[] = {1, 2, 3};
  test::assert_eq(format("{}", Slice{a1, 0}), "[]");
  test::assert_eq(format("{:?}", a1), "[1, 2, 3]");

  int a2[][3] = {{1, 2, 3}, {4, 5, 6}};
  test::assert_eq(format("{:?}", a2), "[[1, 2, 3], [4, 5, 6]]");

  char s[] = "abc";
  test::assert_eq(format("{}", s), "abc");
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
      "  b: [1, 2, 3],\n"
      "}";
  test::assert_eq(format("{#}", s), Str{text});
}

}  // namespace sfc::fmt
