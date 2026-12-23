#pragma once

#include "sfc/alloc/list.h"

namespace sfc::collections {

class StrSet {
  using Block = u64;

  List<char> _buf;
  usize _cnt;

  StrSet(List<char> buf, usize cnt) noexcept;

 public:
  ~StrSet();
  StrSet(StrSet&&) noexcept;
  StrSet& operator=(StrSet&&) noexcept;

  static auto new_() -> StrSet;
  static auto with_capacity(usize capacity) -> StrSet;

 public:
  auto len() const -> usize;

  void reserve(usize add_cnt);

  struct Searcher;
  auto search(Str s) const -> Option<usize>;

  auto insert(Str s) -> Option<usize>;

 public:
  struct BStr;
  struct Iter;
  auto iter() const -> Iter;
};

struct StrSet::Iter : iter::Iterator<Str> {
  Slice<const char> _buf;

 public:
  auto next_blk() -> BStr;
  auto next() -> Option<Str>;
};

}  // namespace sfc::collections
