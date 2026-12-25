#include "sfc/test.h"
#include "sfc/core/fmt.h"
#include "sfc/core/ops.h"

namespace sfc::fmt {

using string::format;

SFC_TEST(str_) {
  const auto p = "hello";
  sfc::assert_eq(format("{}", p), "hello");
}

SFC_TEST(format_segments) {
  sfc::assert_eq(format("literal {"), "literal {");
  sfc::assert_eq(format("left {:04} / {} tail {", 7, 8), "left 0007 / 8 tail {");
  sfc::assert_eq(format("{}{}", 7, 8), "78");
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

struct CountWriter {
  usize len = 0;

 public:
  void write_str(Str s) {
    len += s._len;
  }
};

SFC_TEST(write_string) {
  auto out = string::String::new_();
  fmt::write(out, "{}-{}", 1, "b");
  sfc::assert_eq(out, "1-b");

  // write appends, it does not clear the buffer
  fmt::writeln(out, "{:03}", 7);
  sfc::assert_eq(out, "1-b007\n");
}

SFC_TEST(write_custom_writer) {
  auto out = CountWriter{};
  fmt::write(out, "{}:{}", 12, "ab");
  sfc::assert_eq(out.len, 5U);
}

}  // namespace sfc::fmt
