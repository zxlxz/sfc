#include "sfc/test.h"
#include "sfc/alloc.h"
#include "sfc/collections/str_map.h"

namespace sfc::collections::str_map {

SFC_TEST(insert_get) {
  auto map = StrMap<int>::new_();
  sfc::assert_eq(map.len(), 0U);
  sfc::assert_eq(map.get(Str{"a"}), Option<const int&>{});

  sfc::assert_eq(map.insert(Str{"a"}, 1), Option<int>{});
  sfc::assert_eq(map.insert(Str{"b"}, 2), Option<int>{});
  sfc::assert_eq(map.len(), 2U);

  sfc::assert_eq(map.get(Str{"a"}), Option{1});
  sfc::assert_eq(map.get(Str{"b"}), Option{2});
  sfc::assert_eq(map.get(Str{"c"}), Option<const int&>{});
}

SFC_TEST(insert_overwrite) {
  auto map = StrMap<int>::new_();
  map.insert(Str{"a"}, 1);

  const auto old = map.insert(Str{"a"}, 9);
  sfc::assert_eq(old, Option{1});

  sfc::assert_eq(map.len(), 1U);
  sfc::assert_eq(map.get(Str{"a"}), Option{9});
}

SFC_TEST(try_insert) {
  auto map = StrMap<int>::new_();

  sfc::assert_eq(map.try_insert(Str{"a"}, 1), Option<int>{});
  sfc::assert_eq(map.len(), 1U);

  // key exists, not inserted, return the value back
  const auto ret = map.try_insert(Str{"a"}, 9);
  sfc::assert_eq(ret, Option{9});
  sfc::assert_eq(map.len(), 1U);
  sfc::assert_eq(map.get(Str{"a"}), Option{1});
}

SFC_TEST(get_mut) {
  auto map = StrMap<int>::new_();
  map.insert(Str{"a"}, 1);

  {
    auto val = map.get_mut(Str{"a"});
    sfc::assert_eq(val.is_some(), true);
    *val = 5;
  }
  sfc::assert_eq(map.get(Str{"a"}), Option{5});

  auto miss = map.get_mut(Str{"b"});
  sfc::assert_eq(miss.is_some(), false);
}

SFC_TEST(iter) {
  const Tuple<Str, int> items[] = {{"a", 1}, {"b", 2}};

  auto map = StrMap<int>::new_();
  for (const auto& [key, val] : items) {
    map.insert(key, val);
  }

  map.iter().for_each([&, idx = 0](const auto& kv) mutable {
    sfc::assert_eq(kv._0, items[idx]._0);
    sfc::assert_eq(kv._1, items[idx]._1);
    ++idx;
  });
}

SFC_TEST(grow_many) {
  constexpr auto kN = 1000;
  auto map = StrMap<int>::new_();
  for (int i = 0; i < kN; ++i) {
    // keys longer than one 8-byte block, sharing a common prefix
    const auto key = string::format("key_{}", i);
    sfc::assert_eq(map.insert(key.as_str(), i), Option<int>{});
  }
  sfc::assert_eq(map.len(), usize{kN});

  for (int i = 0; i < kN; ++i) {
    const auto key = string::format("key_{}", i);
    sfc::assert_eq(map.get(key.as_str()), Option{i});
  }
  sfc::assert_eq(map.get(Str{"key_1000"}), Option<const int&>{});
}

SFC_TEST(empty_and_prefix_keys) {
  auto map = StrMap<int>::new_();
  map.insert(Str{}, 0);
  map.insert(Str{"abcdefgh"}, 1);
  map.insert(Str{"abcdefghi"}, 2);

  sfc::assert_eq(map.len(), 3U);
  sfc::assert_eq(map.get(Str{}), Option{0});
  sfc::assert_eq(map.get(Str{"abcdefgh"}), Option{1});
  sfc::assert_eq(map.get(Str{"abcdefghi"}), Option{2});
  sfc::assert_eq(map.get(Str{"abcdef"}), Option<const int&>{});
}

}  // namespace sfc::collections::str_map
