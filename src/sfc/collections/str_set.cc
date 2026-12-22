#include "str_set.h"

namespace sfc::collections {

struct BStr {
  static constexpr usize N = sizeof(u64);
  const u64* _buf;
  usize _len;

 public:
  operator bool() const noexcept {
    return _len != 0;
  }

  auto as_str() const noexcept -> Str {
    const auto ptr = reinterpret_cast<const char*>(_buf);
    const auto tail = (_len - 1) * sizeof(u64);
    auto len = tail;
    while (ptr[len] != 0)
      ++len;
    return {ptr, len};
  }
};

struct BsPats {
  static constexpr usize N = sizeof(u64);

  u64 _head;  // for fast matching
  Str _body;  // whole str

 public:
  static auto from_str(Str s) noexcept -> BsPats {
    auto h = u64{0};
    if (s._len != 0) {
      __builtin_memcpy(&h, s._ptr, cmp::min(s._len, N));
    }
    return BsPats{h, s};
  }

  auto operator==(const BStr& bs) const noexcept -> bool {
    // fast check first
    if (_head != bs._buf[0]) {
      return false;
    }

    // check len
    const auto blk_len = _body._len / N + 1;
    if (blk_len != bs._len) {
      return false;
    }

    // full check
    if (const auto n = _body._len; n >= N) {
      const auto a = (const char*)bs._buf;
      const auto b = _body._ptr;
      return a[n] == 0 && __builtin_memcmp(a + N, b + N, n - N) == 0;
    }

    return true;
  }
};

struct BsIter {
  static constexpr usize N = sizeof(u64);
  Slice<const u64> _buf;

 public:
  static auto is_tail_word(u64 w) noexcept -> bool {
    return ((const u8*)&w)[N - 1] == 0;
  }

  auto next() noexcept -> BStr {
    for (auto i : Range{_buf._len}) {
      if (!is_tail_word(_buf._ptr[i])) continue;

      const auto blen = i + 1;
      const auto bstr = BStr{_buf._ptr, blen};
      _buf = {_buf._ptr + blen, _buf._len - blen};
      return bstr;
    }
    return {};
  }

  auto search(Str s) noexcept -> Option<u32> {
    const auto pat = BsPats::from_str(s);

    auto idx = u32{0};
    while (auto bstr = this->next()) {
      if (pat == bstr) {
        return idx;
      }
      ++idx;
    }
    return {};
  }
};

StrSet::StrSet(List<u64> buf, usize cnt) noexcept : _buf{mem::move(buf)}, _cnt{cnt} {}

StrSet::~StrSet() = default;

StrSet::StrSet(StrSet&& other) noexcept
    : _buf{mem::move(other._buf)}, _cnt{mem::take(other._cnt)} {}

StrSet& StrSet::operator=(StrSet&& other) noexcept {
  mem::swap(*this, other);
  return *this;
}

auto StrSet::new_() -> StrSet {
  return StrSet{List<u64>{}, 0};
}

auto StrSet::with_capacity(usize capacity) -> StrSet {
  return StrSet{List<u64>::with_capacity(capacity), 0};
}

void StrSet::reserve(usize add_cnt) {
  if (add_cnt == 0) {
    return;
  }
  if (add_cnt >= num::max_value<u32>()) {
    panic::panic_fmt({"StrSet::reserve: add_cnt(={}) overflow", add_cnt});
  }

  const auto blk_cnt = add_cnt * 2 + 1;
  _buf.reserve(blk_cnt);
}

auto StrSet::search(Str s) const -> Option<u32> {
  auto iter = BsIter{_buf.as_slice()};
  if (const auto idx = iter.search(s)) {
    return u32(*idx);
  }

  return {};
}

auto StrSet::insert(Str s) -> InsertResult {
  if (const auto idx = this->search(s)) {
    return InsertResult{u32(*idx), false};
  }

  const auto blk_cnt = s._len / sizeof(u64) + 1;
  const auto src_offset = usize(s._ptr) - usize(_buf.as_ptr());
  _buf.reserve(blk_cnt);

  const auto old_len = _buf.len();
  const auto base = (char*)(_buf.as_mut_ptr());
  const auto dst = base + old_len * N;
  if (!s.is_empty()) {
    const auto src = src_offset < old_len * N ? base + src_offset : s._ptr;
    __builtin_memcpy(dst, src, s._len);
  }
  __builtin_memset(dst + s._len, 0, N - s._len % N);
  _buf.set_len(old_len + blk_cnt);

  return InsertResult{u32(_cnt++), true};
}

auto StrSet::iter() const -> Iter {
  return Iter{{}, _buf.as_slice()};
}

auto StrSet::Iter::next() -> Option<Str> {
  auto iter = BsIter{_buf};

  if (auto bstr = iter.next()) {
    _buf = iter._buf;
    return bstr.as_str();
  }
  return {};
}

}  // namespace sfc::collections
