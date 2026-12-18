#include "sfc/test/test.h"
#include "sfc/core/fmt.h"
#include "sfc/core/ops.h"

namespace sfc::fmt::test {

using string::format;

SFC_TEST(str_) {
  const auto p = "hello";
  sfc::assert_eq(format("{}", p), "hello");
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
      "  b: [1, 2, 3],\n"
      "}";
  sfc::assert_eq(format("{#}", s), Str{text});
}

}  // namespace sfc::fmt::test
