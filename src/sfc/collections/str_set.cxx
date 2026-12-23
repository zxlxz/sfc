#include "sfc/test.h"
#include "sfc/collections/str_set.h"

namespace sfc::collections::str_set {

SFC_TEST(insert_search) {
  auto set = StrSet::new_();

  // empty set
  sfc::assert_eq(set.search(Str{"a"}), Option<usize>{});

  sfc::assert_eq(set.insert(Str{"a"}), Option<usize>{});
  sfc::assert_eq(set.insert(Str{"bb"}), Option<usize>{});
  sfc::assert_eq(set.insert(Str{"ccc"}), Option<usize>{});
  sfc::assert_eq(set.insert({}), Option<usize>{});

  // duplicate insert
  sfc::assert_eq(set.insert(Str{"a"}), Option<usize>{0});

  // search
  sfc::assert_eq(set.search(Str{"a"}), Option<usize>{0});
  sfc::assert_eq(set.search(Str{"bb"}), Option<usize>{1});
  sfc::assert_eq(set.search(Str{"ccc"}), Option<usize>{2});
  sfc::assert_eq(set.search(Str{}), Option<usize>{3});
  sfc::assert_eq(set.search(Str{"dddd"}), Option<usize>{});
}

SFC_TEST(long_str) {
  auto set = StrSet::new_();

  const auto s1 = Str{"aaaaaaaaaaaaaaaab"};  // 17byte
  const auto s2 = Str{"aaaaaaaaaaaaaaaa"};   // 16byte
  const auto s3 = Str{"aaaaaaaaaaaaaaa"};    // 15byte

  sfc::assert_eq(set.insert(s1), Option<usize>{});
  sfc::assert_eq(set.insert(s2), Option<usize>{});
  sfc::assert_eq(set.insert(s3), Option<usize>{});

  sfc::assert_eq(set.search(s1), Option<usize>{0});
  sfc::assert_eq(set.search(s2), Option<usize>{1});
  sfc::assert_eq(set.search(s3), Option<usize>{2});

  sfc::assert_eq(set.search(Str{"0123456789abcde"}), Option<usize>{});
  sfc::assert_eq(set.search(Str{"0123456789abcdefX"}), Option<usize>{});

  // duplicates
  sfc::assert_eq(set.insert(s3), Option<usize>{2});
}

SFC_TEST(search_prefix) {
  auto set = StrSet::new_();

  set.insert(Str{"abcdef"});
  set.insert(Str{"ab"});

  // prefix of a longer key must not match
  sfc::assert_eq(set.search(Str{"abc"}), Option<usize>{});
  sfc::assert_eq(set.search(Str{"abcd"}), Option<usize>{});
  sfc::assert_eq(set.search(Str{"abcde"}), Option<usize>{});

  // longer key must not match a shorter one
  sfc::assert_eq(set.search(Str{"a"}), Option<usize>{});

  sfc::assert_eq(set.search(Str{"abcdef"}), Option<usize>{0});
  sfc::assert_eq(set.search(Str{"ab"}), Option<usize>{1});
}

SFC_TEST(search_word_boundary_prefix) {
  auto set = StrSet::new_();
  set.insert("abcdefghX");

  sfc::assert_eq(set.search("abcdefgh"), Option<usize>{});
}

SFC_TEST(insert_after_move) {
  auto src = StrSet::new_();
  src.insert("abcdefghX");
  auto dst = StrSet{mem::move(src)};
  sfc::assert_eq(dst.insert("second"), Option<usize>{});
  sfc::assert_eq(dst.search("second"), Option<usize>{1});
  sfc::assert_eq(src.insert("other"), Option<usize>{});
  sfc::assert_eq(src.search("other"), Option<usize>{0});

  src = mem::move(dst);
  sfc::assert_eq(src.insert("third"), Option<usize>{});
  sfc::assert_eq(src.search("third"), Option<usize>{2});
  sfc::assert_eq(dst.insert("next"), Option<usize>{});
  sfc::assert_eq(dst.search("next"), Option<usize>{1});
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
