#include "sfc/test.h"

namespace sfc::str {

SFC_TEST(constexpr) {
  // is_empty
  static_assert(Str{}.is_empty());
  static_assert(!Str{"abc"}.is_empty());

  // len
  static_assert(Str{}.len() == 0U);
  static_assert(Str{"abc"}.len() == 3U);

  // idx
  static_assert(Str{"abc"}[0] == 'a');
  static_assert(Str{"abc"}[4] == '\0');
}

SFC_TEST(index) {
  const auto s = Str{"01"};
  test::assert_eq(s[0], '0');
  test::assert_eq(s[1], '1');
  test::assert_eq(s[2], '\0');

  test::assert_eq(s[{0, 0}], "");
  test::assert_eq(s[{0, 2}], "01");
  test::assert_eq(s[{0, 3}], "01");

  test::assert_eq(s[{1, 2}], "1");
  test::assert_eq(s[{2, 2}], "");
  test::assert_eq(s[{3, 2}], "");

  test::assert_eq(s[{0, $}], "01");
  test::assert_eq(s[{1, $}], "1");
  test::assert_eq(s[{2, $}], "");
}

SFC_TEST(cmp) {
  const auto s = Str{"abc"};
  test::assert_eq(s, "abc");
  test::assert_ne(s, "ab");
  test::assert_ne(s, "abcd");
}

SFC_TEST(fmt) {
  test::assert_eq(string::format("{}", ""), "");
  test::assert_eq(string::format("{#?}", Str{""}), R"("")");

  test::assert_eq(string::format("{}", "abc"), "abc");
  test::assert_eq(string::format("{#?}", Str{"abc"}), R"("abc")");
}

SFC_TEST(find) {
  const auto s = Str{"ababcd"};

  // char
  test::assert_eq(s.find('a'), Option{0UZ});
  test::assert_eq(s.find('d'), Option{5UZ});
  test::assert_eq(s.find('x'), None{});

  // str
  test::assert_eq(s.find("ab"), Option{0UZ});
  test::assert_eq(s.find("cd"), Option{4UZ});
  test::assert_eq(s.find(""), Option{0UZ});
  test::assert_eq(s.find("ababcd"), Option{0UZ});
  test::assert_eq(s.find("ababcdx"), None{});

  // pred
  test::assert_eq(s.find([](char c) { return c == 'a'; }), Option{0UZ});
  test::assert_eq(s.find([](char c) { return c == 'd'; }), Option{5UZ});
  test::assert_eq(s.find([](char c) { return c == 'x'; }), None{});

  // empty str
  test::assert_eq(Str{}.find('a'), None{});
  test::assert_eq(Str{}.find(""), None{});
}

SFC_TEST(rfind) {
  const auto s = Str{"abcdcd"};

  // char
  test::assert_eq(s.rfind('a'), Option{0UZ});
  test::assert_eq(s.rfind('d'), Option{5UZ});
  test::assert_eq(s.rfind('x'), None{});

  // str
  test::assert_eq(s.rfind("ab"), Option{0UZ});
  test::assert_eq(s.rfind("cd"), Option{4UZ});
  test::assert_eq(s.rfind(""), Option{6UZ});
  test::assert_eq(s.rfind("abcdcd"), Option{0UZ});
  test::assert_eq(s.rfind("xabcdcd"), None{});

  // pred
  test::assert_eq(s.rfind([](char c) { return c == 'a'; }), Option{0UZ});
  test::assert_eq(s.rfind([](char c) { return c == 'd'; }), Option{5UZ});
  test::assert_eq(s.rfind([](char c) { return c == 'x'; }), None{});

  // empty str
  test::assert_eq(Str{}.rfind('a'), None{});
  test::assert_eq(Str{}.rfind(""), None{});
}

SFC_TEST(contains) {
  const auto s = Str{"ababcd"};

  // char
  test::assert_eq(s.contains('a'), true);
  test::assert_eq(s.contains('x'), false);

  // str
  test::assert_eq(s.contains("ab"), true);
  test::assert_eq(s.contains("xy"), false);

  // pred
  test::assert_eq(s.contains([](char c) { return c == 'a'; }), true);
  test::assert_eq(s.contains([](char c) { return c == 'x'; }), false);

  // empty str
  test::assert_eq(Str{}.contains('a'), false);
  test::assert_eq(Str{}.contains(""), false);
}

SFC_TEST(starts_with) {
  const auto s = Str{"ababcd"};

  // char
  test::assert_eq(s.starts_with('a'), true);
  test::assert_eq(s.starts_with('b'), false);

  // str
  test::assert_eq(s.starts_with("ab"), true);
  test::assert_eq(s.starts_with("bc"), false);

  // pred
  test::assert_eq(s.starts_with([](char c) { return c == 'a'; }), true);
  test::assert_eq(s.starts_with([](char c) { return c == 'b'; }), false);

  // empty str
  test::assert_eq(Str{}.starts_with('a'), false);
  test::assert_eq(Str{}.starts_with(""), false);
}

SFC_TEST(ends_with) {
  const auto s = Str{"ababcd"};

  // char
  test::assert_eq(s.ends_with('d'), true);
  test::assert_eq(s.ends_with('c'), false);

  // str
  test::assert_eq(s.ends_with("bcd"), true);
  test::assert_eq(s.ends_with("bc"), false);

  // pred
  test::assert_eq(s.ends_with([](char c) { return c == 'd'; }), true);
  test::assert_eq(s.ends_with([](char c) { return c == 'c'; }), false);

  // empty str
  test::assert_eq(Str{}.ends_with('a'), false);
  test::assert_eq(Str{}.ends_with(""), false);
}

SFC_TEST(trim_start) {
  const auto a = Str{"  \t\nabc  \n\t "};
  test::assert_eq(a.trim_start(), "abc  \n\t ");

  const auto b = Str{"abc  \n\t "};
  test::assert_eq(b.trim_start(), "abc  \n\t ");

  const auto c = Str{"  \t\n"};
  test::assert_eq(c.trim_start(), "");
}

SFC_TEST(trim_start_matches) {
  auto eq_any = [](auto... vals) { return [=](auto ch) { return ((ch == vals) || ...); }; };

  const auto a = Str{"  \t\nabc  \n\t "};
  test::assert_eq(a.trim_start_matches(eq_any(' ')), "\t\nabc  \n\t ");
  test::assert_eq(a.trim_start_matches(eq_any(' ', '\t')), "\nabc  \n\t ");
  test::assert_eq(a.trim_start_matches(eq_any(' ', '\t', '\n')), "abc  \n\t ");
  test::assert_eq(a.trim_start_matches(eq_any(' ', '\t', '\n', 'a')), "bc  \n\t ");

  // str
  test::assert_eq(Str{"xxabcxx"}.trim_start_matches("xx"), "abcxx");
  test::assert_eq(Str{"abc"}.trim_start_matches("abcd"), "abc");

  // empty str
  test::assert_eq(Str{"abc"}.trim_start_matches(""), "abc");

  // all matched
  test::assert_eq(Str{"aaa"}.trim_start_matches('a'), "");
}

SFC_TEST(trim_end) {
  const auto a = Str{"  \t\nabc  \n\t "};
  test::assert_eq(a.trim_end(), "  \t\nabc");

  const auto b = Str{"  \t\nabc"};
  test::assert_eq(b.trim_end(), "  \t\nabc");

  const auto c = Str{"  \t\n"};
  test::assert_eq(c.trim_end(), "");
}

SFC_TEST(trim_end_matches) {
  auto eq_any = [](auto... vals) { return [=](auto ch) { return ((ch == vals) || ...); }; };

  const auto a = Str{"  \t\nabc  \n\t "};
  test::assert_eq(a.trim_end_matches(eq_any(' ')), "  \t\nabc  \n\t");
  test::assert_eq(a.trim_end_matches(eq_any(' ', '\t')), "  \t\nabc  \n");
  test::assert_eq(a.trim_end_matches(eq_any(' ', '\t', '\n')), "  \t\nabc");
  test::assert_eq(a.trim_end_matches(eq_any(' ', '\t', '\n', 'c')), "  \t\nab");

  // str
  test::assert_eq(Str{"xxabcxx"}.trim_end_matches("xx"), "xxabc");
  test::assert_eq(Str{"abc"}.trim_end_matches("abcd"), "abc");

  // empty str
  test::assert_eq(Str{"abc"}.trim_end_matches(""), "abc");

  // all matched
  test::assert_eq(Str{"aaa"}.trim_end_matches('a'), "");
}

SFC_TEST(trim) {
  const auto a = Str{"  \t\nabc  \n\t "};
  test::assert_eq(a.trim(), "abc");

  const auto b = Str{"  \t\nabc"};
  test::assert_eq(b.trim(), "abc");

  const auto c = Str{"abc  \n\t "};
  test::assert_eq(c.trim(), "abc");

  const auto d = Str{"  \t\n"};
  test::assert_eq(d.trim(), "");
}

SFC_TEST(trim_matches) {
  auto eq_any = [](auto... vals) { return [=](auto ch) { return ((ch == vals) || ...); }; };

  const auto a = Str{"  \t\nabc  \n\t "};
  test::assert_eq(a.trim_matches(eq_any(' ')), "\t\nabc  \n\t");
  test::assert_eq(a.trim_matches(eq_any(' ', '\t')), "\nabc  \n");
  test::assert_eq(a.trim_matches(eq_any(' ', '\t', '\n')), "abc");
  test::assert_eq(a.trim_matches(eq_any(' ', '\t', '\n', 'a')), "bc");

  // str
  test::assert_eq(Str{"xxabcxx"}.trim_matches("xx"), "abc");

  // empty str
  test::assert_eq(Str{"abc"}.trim_matches(""), "abc");

  // all matched
  test::assert_eq(Str{"aaa"}.trim_matches('a'), "");
  test::assert_eq(Str{"xx"}.trim_matches("x"), "");
}

SFC_TEST(split_once) {
  const auto s = Str{"a,b;c"};
  {
    const auto t = s.split_once(',');
    test::assert_eq(t, Option{Tuple{Str{"a"}, Str{"b;c"}}});
  }

  {
    const auto t = s.split_once(';');
    test::assert_eq(t, Option{Tuple{Str{"a,b"}, Str{"c"}}});
  }

  // str
  {
    const auto t = s.split_once(",b");
    test::assert_eq(t, Option{Tuple{Str{"a"}, Str{";c"}}});
  }

  // not found
  test::assert_eq(s.split_once('x').is_some(), false);
  test::assert_eq(Str{}.split_once(',').is_some(), false);
}

SFC_TEST(rsplit_once) {
  const auto s = Str{"a,b,c"};

  // char
  {
    const auto [a, b] = s.rsplit_once(',').unwrap_or({{}, {}});
    test::assert_eq(a, "a,b");
    test::assert_eq(b, "c");
  }

  // str
  {
    const auto [a, b] = s.rsplit_once(",c").unwrap_or({{}, {}});
    test::assert_eq(a, "a,b");
    test::assert_eq(b, "");
  }

  // not found
  test::assert_eq(s.rsplit_once('x').is_some(), false);
  test::assert_eq(Str{}.rsplit_once(',').is_some(), false);
}

SFC_TEST(split_at) {
  const auto s = Str{"abcd"};

  const auto [a, b] = s.split_at(2);
  test::assert_eq(a, "ab");
  test::assert_eq(b, "cd");

  const auto [c, d] = s.split_at(0);
  test::assert_eq(c, "");
  test::assert_eq(d, "abcd");

  // out of range
  const auto [e, f] = s.split_at(9);
  test::assert_eq(e, "abcd");
  test::assert_eq(f, "");
}

SFC_TEST(iter) {
  const auto s = Str{"abc"};

  test::assert_eq(s.iter().count(), 3U);
  test::assert_eq(Str{}.iter().count(), 0U);

  auto it = s.iter();
  const auto a = it.next().unwrap_or('\0');
  const auto d = it.next_back().unwrap_or('\0');
  test::assert_eq(a, 'a');
  test::assert_eq(d, 'c');
  test::assert_eq(it.count(), 1U);
}

SFC_TEST(chars) {
  const auto s = Str{"abc"};
  test::assert_eq(s.chars().count(), 3U);
  test::assert_eq(s.chars().next(), Option{U'a'});
  test::assert_eq(Str{}.chars().count(), 0U);
}

SFC_TEST(as_bytes) {
  const auto s = Str{"abc"};
  test::assert_eq(s.as_bytes().len(), 3U);
  test::assert_eq(s.as_bytes()[0], 'a');
  test::assert_eq(s.as_bytes()[2], 'c');
}

SFC_TEST(parse_uint) {
  // u32
  test::assert_eq(Str{"0"}.parse<u64>(), Option{0U});
  test::assert_eq(Str{"123"}.parse<u64>(), Option{123U});
  test::assert_eq(Str{"4294967295"}.parse<u32>(), Option{0xFFFFFFFFU});

  // hex
  test::assert_eq(Str{"0xff"}.parse<u64>(), Option{0xFFU});
  test::assert_eq(Str{"0xFF"}.parse<u64>(), Option{0xFFU});
  test::assert_eq(Str{"0b1010"}.parse<u64>(), Option{0xAU});
  test::assert_eq(Str{"0755"}.parse<u64>(), Option{0755U});

  // Invalid cases
  test::assert_eq(Str{""}.parse<u64>(), None{});
  test::assert_eq(Str{"-123"}.parse<u64>(), None{});
  test::assert_eq(Str{"abc"}.parse<u64>(), None{});
}

SFC_TEST(parse_sint) {
  // i32
  test::assert_eq(Str{"0"}.parse<i32>(), Option{0L});
  test::assert_eq(Str{"123"}.parse<i32>(), Option{123L});
  test::assert_eq(Str{"-123"}.parse<i32>(), Option{-123L});
  test::assert_eq(Str{"-2147483648"}.parse<i32>(), Option{-2147483648});
  test::assert_eq(Str{"2147483647"}.parse<i32>(), Option{2147483647});

  // i32 overflow
  test::assert_eq(Str{"-21474836481"}.parse<i32>(), Option<i32>{});
  test::assert_eq(Str{"21474836471"}.parse<i32>(), Option<i32>{});

  // i64
  test::assert_eq(Str{"-21474836481"}.parse<i64>(), Option{-21474836481});
  test::assert_eq(Str{"21474836471"}.parse<i64>(), Option{21474836471});

  // hex
  test::assert_eq(Str{"0xff"}.parse<i64>(), Option{0xFFL});
  test::assert_eq(Str{"-0xff"}.parse<i64>(), Option{-0xFFL});

  // Invalid cases
  test::assert_eq(Str{""}.parse<i64>(), None{});
  test::assert_eq(Str{"abc"}.parse<i64>(), None{});
}

SFC_TEST(parse_flt) {
  test::assert_eq(Str{"3.14"}.parse<f64>(), Option{3.14});
  test::assert_eq(Str{"-3.14"}.parse<f64>(), Option{-3.14});
  test::assert_eq(Str{"0.0"}.parse<f64>(), Option{0.0});
  test::assert_eq(Str{"123.456"}.parse<f64>(), Option{123.456});
  test::assert_eq(Str{"1.5"}.parse<f32>(), Option{1.5F});

  // Invalid cases
  test::assert_eq(Str{""}.parse<f64>(), None{});
  test::assert_eq(Str{"abc"}.parse<f64>(), None{});
}

SFC_TEST(parse_exp) {
  test::assert_eq(Str{"1e10"}.parse<f64>(), Option{1e10});
  test::assert_eq(Str{"1E10"}.parse<f64>(), Option{1E10});
  test::assert_eq(Str{"1.5e2"}.parse<f64>(), Option{150.0});
  test::assert_eq(Str{"1.5e-2"}.parse<f64>(), Option{0.015});
  test::assert_eq(Str{"-1.5e2"}.parse<f64>(), Option{-150.0});
  test::assert_eq(Str{"-1.5e-2"}.parse<f64>(), Option{-0.015});
  test::assert_eq(Str{"1e-10"}.parse<f64>(), Option{1e-10});
}

}  // namespace sfc::str
