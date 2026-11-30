

#include "sfc/test/test.h"
#include "sfc/collections.h"
#include "sfc/serde/json.h"

namespace sfc::serde::json::test {

SFC_TEST(serde_null) {
  // ser
  sfc::assert_eq(json::to_string(Unit{}), "null");

  // des ok
  sfc::assert_eq(Deserializer{"null"}.deserialize_null(), Ok{Unit{}});

  // des err
  sfc::assert_eq(Deserializer{"nul"}.deserialize_null(), Err{Error::InvalidToken});
}

SFC_TEST(serde_bool) {
  // ser
  sfc::assert_eq(json::to_string(true), "true");
  sfc::assert_eq(json::to_string(false), "false");

  // des ok
  sfc::assert_eq(Deserializer{"true"}.deserialize_bool(), Ok{true});
  sfc::assert_eq(Deserializer{"false"}.deserialize_bool(), Ok{false});

  // des err
  sfc::assert_eq(Deserializer{"tru"}.deserialize_bool(), Err{Error::InvalidToken});
  sfc::assert_eq(Deserializer{"falsee"}.deserialize_bool(), Err{Error::InvalidToken});
}

SFC_TEST(serde_int) {
  // ser
  sfc::assert_eq(json::to_string(123), "123");
  sfc::assert_eq(json::to_string(-123), "-123");

  // des ok
  sfc::assert_eq(Deserializer{"123"}.deserialize_int<i32>(), Ok{123});
  sfc::assert_eq(Deserializer{"-123"}.deserialize_int<i32>(), Ok{-123});

  // des err: not number
  sfc::assert_eq(Deserializer{"abc"}.deserialize_int<i32>(), Err{Error::InvalidToken});

  // des err: parse failed
  sfc::assert_eq(Deserializer{"12a3"}.deserialize_int<i32>(), Err{Error::InvalidNumber});
  sfc::assert_eq(Deserializer{"-12a3"}.deserialize_int<i32>(), Err{Error::InvalidNumber});

  // des err: overflow
  sfc::assert_eq(Deserializer{"123456789"}.deserialize_int<i8>(), Err{Error::InvalidNumber});
}

SFC_TEST(serde_flt) {
  // ser
  sfc::assert_eq(json::to_string(1.2), "1.200000");
  sfc::assert_eq(json::to_string(-1.2), "-1.200000");

  // des ok
  sfc::assert_eq(Deserializer{"1.2"}.deserialize_flt<f64>(), Ok{1.2});
  sfc::assert_eq(Deserializer{"-1.2"}.deserialize_flt<f64>(), Ok{-1.2});

  // des ok: scientific format
  sfc::assert_eq(Deserializer{"1.2e3"}.deserialize_flt<f64>(), Ok{1.2e3});
  sfc::assert_eq(Deserializer{"-1.2e3"}.deserialize_flt<f64>(), Ok{-1.2e3});

  // des err: not number
  sfc::assert_eq(Deserializer{"abc"}.deserialize_flt<f64>(), Err{Error::InvalidToken});

  // des err: parse failed
  sfc::assert_eq(Deserializer{"1.2a"}.deserialize_flt<f64>(), Err{Error::InvalidNumber});
  sfc::assert_eq(Deserializer{"-1.2a"}.deserialize_flt<f64>(), Err{Error::InvalidNumber});
}

SFC_TEST(serde_str) {
  // ser
  sfc::assert_eq(json::to_string("abc"), "\"abc\"");
  sfc::assert_eq(json::to_string("a b c"), "\"a b c\"");

  // des ok
  sfc::assert_eq(Deserializer{"\"abc\""}.deserialize_str(), Ok{Str{"abc"}});
  sfc::assert_eq(Deserializer{"\"a b c\""}.deserialize_str(), Ok{Str{"a b c"}});

  // des err: not string
  sfc::assert_eq(Deserializer{"abc"}.deserialize_str(), Err{Error::InvalidToken});

  // des err: unclosed string
  sfc::assert_eq(Deserializer{"\"abc"}.deserialize_str(), Err{Error::InvalidString});
}

SFC_TEST(serde_seq) {
  // ser
  const int buf[] = {0, 1, 2};
  sfc::assert_eq(json::to_string(Slice{buf, 0}), "[]");
  sfc::assert_eq(json::to_string(Slice{buf, 3}), "[0, 1, 2]");

  // des
  const auto s1 = Str{"[]"};
  const auto s2 = Str{"[0, 1, 2]"};

  auto res1 = List<int>::deserialize(Deserializer{s1});
  auto res2 = List<int>::deserialize(Deserializer{s2});
  sfc::assert_eq(res1.is_ok(), true);
  sfc::assert_eq(res2.is_ok(), true);
  sfc::assert_eq(res1.as_ok()->len(), 0U);
  sfc::assert_eq(res2.as_ok()->len(), 3U);
}

SFC_TEST(serde_map) {
  // {"a":1,"b":2}
  {
    // auto m = collections::StrMap<int>::new_();
    // m.insert(String::from("a"), 1);
    // m.insert(String::from("b"), 2);
    // sfc::assert_eq(json::to_string(m), "{\"a\": 1, \"b\": 2}");
  }

  {
    // auto des = Deserializer::from_str("{\"a\":1,\"b\":2}");
    // auto m = collections::StrMap<int>::deserialize(des).unwrap();
    // sfc::assert_eq(m.len(), 2U);
    // sfc::assert_eq(m.get(Str{"a"}), Option{1});
    // sfc::assert_eq(m.get(Str{"b"}), Option{2});
  }
}

}  // namespace sfc::serde::json::test
