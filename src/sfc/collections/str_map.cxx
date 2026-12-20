#include "sfc/test.h"
#include "sfc/collections/str_map.h"

namespace sfc::collections::str_map {

SFC_TEST(insert_get) {
  auto map = StrMap<int>::new_();
  test::assert_eq(map.len(), 0U);
  test::assert_eq(map.get(Str{"a"}), Option<const int&>{});

  test::assert_eq(map.insert(Str{"a"}, 1), Option<int>{});
  test::assert_eq(map.insert(Str{"b"}, 2), Option<int>{});
  test::assert_eq(map.len(), 2U);

  test::assert_eq(map.get(Str{"a"}), Option{1});
  test::assert_eq(map.get(Str{"b"}), Option{2});
  test::assert_eq(map.get(Str{"c"}), Option<const int&>{});
}

SFC_TEST(insert_overwrite) {
  auto map = StrMap<int>::new_();
  map.insert(Str{"a"}, 1);

  const auto old = map.insert(Str{"a"}, 9);
  test::assert_eq(old, Option{1});

  test::assert_eq(map.len(), 1U);
  test::assert_eq(map.get(Str{"a"}), Option{9});
}

SFC_TEST(try_insert) {
  auto map = StrMap<int>::new_();

  test::assert_eq(map.try_insert(Str{"a"}, 1), Option<int>{});
  test::assert_eq(map.len(), 1U);

  // key exists, not inserted, return the value back
  const auto ret = map.try_insert(Str{"a"}, 9);
  test::assert_eq(ret, Option{9});
  test::assert_eq(map.len(), 1U);
  test::assert_eq(map.get(Str{"a"}), Option{1});
}

SFC_TEST(get_mut) {
  auto map = StrMap<int>::new_();
  map.insert(Str{"a"}, 1);

  {
    auto val = map.get_mut(Str{"a"});
    test::assert_eq(val.is_some(), true);
    *val = 5;
  }
  test::assert_eq(map.get(Str{"a"}), Option{5});

  auto miss = map.get_mut(Str{"b"});
  test::assert_eq(miss.is_some(), false);
}

SFC_TEST(iter) {
  const Tuple<Str, int> items[] = {{"a", 1}, {"b", 2}};

  auto map = StrMap<int>::new_();
  for (const auto& [key, val] : items) {
    map.insert(key, val);
  }

  map.iter().for_each([&, idx = 0](const auto& kv) mutable {
    test::assert_eq(kv._0, items[idx]._0);
    test::assert_eq(kv._1, items[idx]._1);
    ++idx;
  });
}

}  // namespace sfc::collections::str_map
