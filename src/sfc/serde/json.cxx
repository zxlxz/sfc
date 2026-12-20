

#include "sfc/test.h"
#include "sfc/collections.h"
#include "sfc/serde/json.h"

namespace sfc::serde::json {

SFC_TEST(serde_null) {
  // ser
  test::assert_eq(json::to_string(Unit{}), "null");

  // des ok
  test::assert_eq(Deserializer{"null"}.deserialize_null(), Ok{Unit{}});

  // des err
  test::assert_eq(Deserializer{"nul"}.deserialize_null(), Err{Error::InvalidToken});
}

SFC_TEST(serde_bool) {
  // ser
  test::assert_eq(json::to_string(true), "true");
  test::assert_eq(json::to_string(false), "false");

  // des ok
  test::assert_eq(Deserializer{"true"}.deserialize_bool(), Ok{true});
  test::assert_eq(Deserializer{"false"}.deserialize_bool(), Ok{false});

  // des err
  test::assert_eq(Deserializer{"tru"}.deserialize_bool(), Err{Error::InvalidToken});
  test::assert_eq(Deserializer{"falsee"}.deserialize_bool(), Err{Error::InvalidToken});
}

SFC_TEST(serde_int) {
  // ser
  test::assert_eq(json::to_string(123), "123");
  test::assert_eq(json::to_string(-123), "-123");

  // des ok
  test::assert_eq(Deserializer{"123"}.deserialize_int<i32>(), Ok{123});
  test::assert_eq(Deserializer{"-123"}.deserialize_int<i32>(), Ok{-123});

  // des err: not number
  test::assert_eq(Deserializer{"abc"}.deserialize_int<i32>(), Err{Error::InvalidToken});

  // des err: parse failed
  test::assert_eq(Deserializer{"12a3"}.deserialize_int<i32>(), Err{Error::InvalidNumber});
  test::assert_eq(Deserializer{"-12a3"}.deserialize_int<i32>(), Err{Error::InvalidNumber});

  // des err: overflow
  test::assert_eq(Deserializer{"123456789"}.deserialize_int<i8>(), Err{Error::InvalidNumber});
}

SFC_TEST(serde_flt) {
  // ser
  test::assert_eq(json::to_string(1.2), "1.200000");
  test::assert_eq(json::to_string(-1.2), "-1.200000");

  // des ok
  test::assert_eq(Deserializer{"1.2"}.deserialize_flt<f64>(), Ok{1.2});
  test::assert_eq(Deserializer{"-1.2"}.deserialize_flt<f64>(), Ok{-1.2});

  // des ok: scientific format
  test::assert_eq(Deserializer{"1.2e3"}.deserialize_flt<f64>(), Ok{1.2e3});
  test::assert_eq(Deserializer{"-1.2e3"}.deserialize_flt<f64>(), Ok{-1.2e3});

  // des err: not number
  test::assert_eq(Deserializer{"abc"}.deserialize_flt<f64>(), Err{Error::InvalidToken});

  // des err: parse failed
  test::assert_eq(Deserializer{"1.2a"}.deserialize_flt<f64>(), Err{Error::InvalidNumber});
  test::assert_eq(Deserializer{"-1.2a"}.deserialize_flt<f64>(), Err{Error::InvalidNumber});
}

SFC_TEST(serde_str) {
  // ser
  test::assert_eq(json::to_string("abc"), "\"abc\"");
  test::assert_eq(json::to_string("a b c"), "\"a b c\"");

  // des ok
  test::assert_eq(Deserializer{"\"abc\""}.deserialize_str(), Ok{Str{"abc"}});
  test::assert_eq(Deserializer{"\"a b c\""}.deserialize_str(), Ok{Str{"a b c"}});

  // des err: not string
  test::assert_eq(Deserializer{"abc"}.deserialize_str(), Err{Error::InvalidToken});

  // des err: unclosed string
  test::assert_eq(Deserializer{"\"abc"}.deserialize_str(), Err{Error::InvalidString});
}

SFC_TEST(serde_seq) {
  // ser
  const int buf[] = {0, 1, 2};
  test::assert_eq(json::to_string(Slice{buf, 0}), "[]");
  test::assert_eq(json::to_string(Slice{buf, 3}), "[0, 1, 2]");

  // des
  auto s1 = Deserializer{"[]"};
  auto res1 = List<int>::deserialize(s1);
  test::assert_eq(res1.is_ok(), true);
  test::assert_eq(res1.as_ok()->len(), 0U);

  auto s2 = Deserializer{"[0, 1, 2]"};
  auto res2 = List<int>::deserialize(s2);
  test::assert_eq(res2.is_ok(), true);
  test::assert_eq(res2.as_ok()->len(), 3U);
}

SFC_TEST(serde_map) {
  // ser
  auto m1 = collections::StrMap<int>::new_();
  m1.insert(Str{"a"}, 1);
  m1.insert(Str{"b"}, 2);
  test::assert_eq(json::to_string(m1), "{\"a\": 1, \"b\": 2}");

  // des
  auto s1 = Deserializer{"{\"a\": 1, \"b\": 2}"};
  auto res1 = collections::StrMap<int>::deserialize(s1);
  test::assert_eq(res1.is_ok(), true);

  const auto& m2 = res1.unwrap_unchecked();
  test::assert_eq(m2.len(), 2U);
  test::assert_eq(m2.get(Str{"a"}), Option{1});
  test::assert_eq(m2.get(Str{"b"}), Option{2});
}

}  // namespace sfc::serde::json
