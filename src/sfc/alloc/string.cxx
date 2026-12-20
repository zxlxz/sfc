#include "sfc/test.h"

namespace sfc::string {

using String = sfc::String;

SFC_TEST(property) {
  const auto test_str = String::from("abc");
  const auto null_str = String::from("");

  test::assert_eq(test_str.len(), 3U);
  test::assert_eq(test_str.is_empty(), false);

  test::assert_eq(null_str.len(), 0U);
  test::assert_eq(null_str.is_empty(), true);
}

SFC_TEST(index) {
  const auto s = String::from("abc");

  test::assert_eq((s[{0, $}]), "abc");
  test::assert_eq((s[{0, 2}]), "ab");
  test::assert_eq((s[{0, 8}]), "abc");

  test::assert_eq((s[{1, $}]), "bc");
  test::assert_eq((s[{1, 2}]), "b");

  test::assert_eq((s[{8, 9}]), "");
}

SFC_TEST(cmp) {
  const auto s = String::new_();
  test::assert_eq(s == "", true);       // String == cstr_t
  test::assert_eq("" == s, true);       // cstr_t == String
  test::assert_eq(s == Str{""}, true);  // String == Str
  test::assert_eq(Str{""} == s, true);  // Str == String

  const auto abc = String::from("abc");
  test::assert_eq(abc, "abc");
  test::assert_ne(abc, "ab");
}

SFC_TEST(find) {
  const auto s = String::from("abc");

  test::assert_eq(s.find('a'), Option<usize>{0UL});
  test::assert_eq(s.find('b'), Option<usize>{1UL});
  test::assert_eq(s.rfind('c'), Option<usize>{2UL});
  test::assert_eq(s.find('d'), Option<usize>{});
}

SFC_TEST(rfind) {
  const auto s = String::from("abc");

  test::assert_eq(s.rfind('a'), Option<usize>{0UL});
  test::assert_eq(s.rfind('b'), Option<usize>{1UL});
  test::assert_eq(s.rfind('c'), Option<usize>{2UL});
  test::assert_eq(s.rfind('d'), Option<usize>{});
}

}  // namespace sfc::string
