#pragma once

#include "sfc/alloc/list.h"

namespace sfc::collections {

class StrSet {
  static constexpr usize kAvgLen = 16U;
  static constexpr usize kMaxLen = 255;

  List<u8> _buf;
  usize _cnt;

  StrSet(List<u8> buf, usize cnt) noexcept;

 public:
  ~StrSet();
  StrSet(StrSet&&) noexcept;
  StrSet& operator=(StrSet&&) noexcept;

  static auto new_() -> StrSet;
  static auto with_capacity(usize capacity) -> StrSet;

 public:
  auto len() const -> usize;

  void reserve(usize add_cnt);

  // Returns the uid of `s` if it is present.
  auto search(Str s) const -> Option<usize>;

  // Returns the uid of `s`, inserting it if absent.
  // Panics if `s` is longer than `kMaxLen`.
  auto insert(Str s) -> usize;

 public:
  struct Iter;
  auto iter() const -> Iter;
};

struct StrSet::Iter : iter::Iterator<Str> {
  Slice<const u8> _buf;

 public:
  auto next() -> Option<Str>;
};

}  // namespace sfc::collections
