#include <format>
#include <map>
#include <string>

#include "sfc/test.h"
#include "sfc/collections.h"
#include "test.h"

namespace sfc::collections::perf {

struct KeyVal {
  std::string key;
  int value;

 public:
  auto sfc_key() const -> Str {
    return Str{key.c_str(), key.size()};
  }
};

void sfc_map_insert_query(usize n, usize k, const KeyVal item[]) {
  auto map = StrMap<int>::new_();
  map.reserve(n);

  for (usize i = 0; i < n; ++i) {
    const auto& val = item[i].value;
    (void)map.insert(item[i].sfc_key(), val);
  }

  auto cnt = usize{0};
  for (usize q = 0; q < k * n; ++q) {
    const auto key = item[q % n].sfc_key();
    const auto val = map.get(key);
    if (val.is_some()) {
      cnt += 1;
    }
  }

  sfc::assert_eq(cnt, k * n);
}

void std_map_insert_query(usize n, usize k, const KeyVal item[]) {
  auto map = std::map<std::string, int>{};

  for (usize i = 0; i < n; ++i) {
    const auto& key = item[i].key;
    const auto& val = item[i].value;
    (void)map.insert({key, val});
  }

  auto cnt = usize{0};
  for (usize q = 0; q < k * n; ++q) {
    const auto& key = item[q % n].key;
    const auto it = map.find(key);
    if (it != map.end()) {
      cnt += 1;
    }
  }

  sfc::assert_eq(cnt, k * n);
}

SFC_TEST(map_insert_query) {
  auto items = List<KeyVal>::new_();
  for (usize i = 0; i < 100; ++i) {
    auto key = std::format("key-{0}", i);
    items.push({mem::move(key), int(i)});
  }

  const auto n = 10U;
  const auto k = 200U;
  const auto loop = 200;
  sfc::perf_test_n("sfc_map", loop, [&](usize) { sfc_map_insert_query(n, k, items.as_ptr()); });
  sfc::perf_test_n("std_map", loop, [&](usize) { std_map_insert_query(n, k, items.as_ptr()); });
}

}  // namespace sfc::collections::perf
