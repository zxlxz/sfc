#pragma once

#include "sfc/alloc/list.h"

namespace sfc::collections {

struct BStr;
struct BsIter;

class StrSet {
  static constexpr usize N = sizeof(u64);
  // 1. _buf's memory contains list of strings.
  // 2. each str, will tail `0`, padding with 0 to fit `kAlignSize` bytes
  // 2. _buf can convert to Block, to fast search.
  List<u64> _buf;
  usize _cnt;

  StrSet(List<u64> buf, usize cnt) noexcept;

 public:
  ~StrSet();
  StrSet(StrSet&&) noexcept;
  StrSet& operator=(StrSet&&) noexcept;

  static auto new_() -> StrSet;
  static auto with_capacity(usize capacity) -> StrSet;

 public:
  void reserve(usize add_cnt);

  auto search(Str s) const -> Option<u32>;

  struct InsertResult {
    u32 idx;
    bool inserted;
  };
  auto insert(Str s) -> InsertResult;

 public:
  struct Iter;
  auto iter() const -> Iter;
};

struct StrSet::Iter : iter::Iterator<Str> {
  Slice<const u64> _buf;

 public:
  auto next() -> Option<Str>;
};

}  // namespace sfc::collections
