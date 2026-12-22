#include "sfc/test.h"
#include "sfc/collections/str_set.h"

namespace sfc::collections::str_set {

SFC_TEST(insert_search) {
  auto set = StrSet::new_();

  // empty set
  sfc::assert_eq(set.search(Str{"a"}), Option<u32>{});

  const auto a = set.insert(Str{"a"});
  sfc::assert_eq(a.idx, 0U);
  sfc::assert_eq(a.inserted, true);

  const auto b = set.insert(Str{"bb"});
  sfc::assert_eq(b.idx, 1U);
  sfc::assert_eq(b.inserted, true);

  const auto c = set.insert(Str{"ccc"});
  sfc::assert_eq(c.idx, 2U);
  sfc::assert_eq(c.inserted, true);

  const auto d = set.insert({});
  sfc::assert_eq(d.idx, 3U);
  sfc::assert_eq(d.inserted, true);

  // duplicate insert
  const auto a2 = set.insert(Str{"a"});
  sfc::assert_eq(a2.idx, 0U);
  sfc::assert_eq(a2.inserted, false);

  // search
  sfc::assert_eq(set.search(Str{"a"}), Option{0U});
  sfc::assert_eq(set.search(Str{"bb"}), Option{1U});
  sfc::assert_eq(set.search(Str{"ccc"}), Option{2U});
  sfc::assert_eq(set.search(Str{}), Option{3U});
  sfc::assert_eq(set.search(Str{"dddd"}), Option<u32>{});
}

SFC_TEST(long_str) {
  auto set = StrSet::new_();

  const auto s1 = Str{"aaaaaaaaaaaaaaaab"};  // 17byte
  const auto s2 = Str{"aaaaaaaaaaaaaaaa"};   // 16byte
  const auto s3 = Str{"aaaaaaaaaaaaaaa"};    // 15byte

  const auto r1 = set.insert(s1);
  const auto r2 = set.insert(s2);
  const auto r3 = set.insert(s3);
  sfc::assert_eq(r1.inserted, true);
  sfc::assert_eq(r2.inserted, true);
  sfc::assert_eq(r3.inserted, true);

  sfc::assert_ne(r1.idx, r2.idx);
  sfc::assert_ne(r1.idx, r3.idx);
  sfc::assert_ne(r2.idx, r3.idx);

  sfc::assert_eq(set.search(s1), Option{r1.idx});
  sfc::assert_eq(set.search(s2), Option{r2.idx});
  sfc::assert_eq(set.search(s3), Option{r3.idx});

  sfc::assert_eq(set.search(Str{"0123456789abcde"}), Option<u32>{});
  sfc::assert_eq(set.search(Str{"0123456789abcdefX"}), Option<u32>{});

  // duplicates
  const auto s3_again = set.insert(s3);
  sfc::assert_eq(s3_again.idx, r3.idx);
  sfc::assert_eq(s3_again.inserted, false);
}

SFC_TEST(search_prefix) {
  auto set = StrSet::new_();

  set.insert(Str{"abcdef"});
  set.insert(Str{"ab"});

  // prefix of a longer key must not match
  sfc::assert_eq(set.search(Str{"abc"}), Option<u32>{});
  sfc::assert_eq(set.search(Str{"abcd"}), Option<u32>{});
  sfc::assert_eq(set.search(Str{"abcde"}), Option<u32>{});

  // longer key must not match a shorter one
  sfc::assert_eq(set.search(Str{"a"}), Option<u32>{});

  sfc::assert_eq(set.search(Str{"abcdef"}), Option{0U});
  sfc::assert_eq(set.search(Str{"ab"}), Option{1U});
}

SFC_TEST(search_word_boundary_prefix) {
  auto set = StrSet::new_();
  set.insert("abcdefghX");

  sfc::assert_eq(set.search("abcdefgh"), Option<u32>{});
}

SFC_TEST(insert_after_move) {
  auto src = StrSet::new_();
  src.insert("abcdefghX");
  auto dst = StrSet{mem::move(src)};
  sfc::assert_eq(dst.insert("second").idx, 1U);
  sfc::assert_eq(src.insert("other").idx, 0U);

  src = mem::move(dst);
  sfc::assert_eq(src.insert("third").idx, 2U);
  sfc::assert_eq(dst.insert("next").idx, 1U);
}

SFC_TEST(iter) {
  auto set = StrSet::new_();
  sfc::assert_eq(set.iter().next(), Option<Str>{});

  const Str items[] = {
      "a",
      "",
      "bb",
      "aaaaaaaaaaaaaaa",                   // 15 bytes
      "aaaaaaaaaaaaaaaa",                  // 16 bytes
      "aaaaaaaaaaaaaaaab",                 // 17 bytes
      "0123456789abcdef0123456789abcdef",  // 32 bytes
  };

  for (const auto& item : items) {
    set.insert(item);
  }

  set.iter().for_each([&, idx = 0](Str s) mutable {
    sfc::assert_eq(s, items[idx]);
    idx += 1;
  });
}

}  // namespace sfc::collections::str_set
