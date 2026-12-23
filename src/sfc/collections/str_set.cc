#include "str_set.h"

namespace sfc::collections {

struct StrSet::BStr {
  static constexpr usize N = sizeof(u64);
  const Block* _blk;
  usize _cnt;

 public:
  operator bool() const noexcept {
    return _cnt != 0;
  }

  // `str_len` is not a constant-time operation;
  // it scans the tail of the string to find the null terminator.
  auto str_len() const -> usize {
    if (_cnt == 0) {
      return 0;
    }

    auto blk_len = [](Block blk) -> usize {
      auto pb = (const u8*)&blk;
      auto cnt = usize{0};
      while (cnt < sizeof(Block) && pb[cnt] != 0) {
        ++cnt;
      }
      return cnt;
    };

    const auto tail_len = blk_len(_blk[_cnt - 1]);
    return (_cnt - 1) * sizeof(Block) + tail_len;
  }

  auto as_str() const noexcept -> Str {
    const auto n = this->str_len();
    return {(const char*)_blk, n};
  }

  auto match(Block head, Str body) const -> bool {
    if (_cnt == 0) {
      return false;
    }

    // 1. test first
    if (_blk[0] != head) {
      return false;
    }

    // 2. test length
    const auto str_len = this->str_len();
    if (str_len != body._len) {
      return false;
    }

    // 3. whole string comparison
    const auto a = (const char*)_blk;
    const auto b = body._ptr;
    return __builtin_memcmp(a, b, str_len) == 0;
  }
};

StrSet::StrSet(List<char> buf, usize cnt) noexcept : _buf{mem::move(buf)}, _cnt{cnt} {}

StrSet::~StrSet() = default;

StrSet::StrSet(StrSet&& other) noexcept
    : _buf{mem::move(other._buf)}, _cnt{mem::take(other._cnt)} {}

StrSet& StrSet::operator=(StrSet&& other) noexcept {
  mem::swap(*this, other);
  return *this;
}

auto StrSet::new_() -> StrSet {
  return StrSet{List<char>{}, 0};
}

auto StrSet::len() const -> usize {
  return _cnt;
}

auto StrSet::with_capacity(usize capacity) -> StrSet {
  constexpr usize kMeanStrLen = 16U;
  const auto buf_cap = num::saturating_mul(capacity, kMeanStrLen);
  return StrSet{List<char>::with_capacity(buf_cap), 0};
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

auto StrSet::search(Str s) const -> Option<usize> {
  auto head = Block{0};
  auto body = s;
  if (s._len > 0) {
    __builtin_memcpy(&head, s._ptr, cmp::min(sizeof(Block), s._len));
  }

  auto idx = usize{0};

  auto iter = this->iter();
  while (auto bstr = iter.next_blk()) {
    if (bstr.match(head, body)) {
      return idx;
    }
    ++idx;
  }

  return {};
}

auto StrSet::insert(Str s) -> Option<usize> {
  if (const auto pos = this->search(s)) {
    return pos;
  }

  const auto aligned_size = __builtin_align_up(s._len + 1, sizeof(Block));
  const auto padding_size = aligned_size - s._len;
  _buf.reserve(aligned_size);

  const auto tail = _buf.as_mut_ptr() + _buf.len();
  if (s._len > 0) {
    __builtin_memcpy(tail, s._ptr, s._len);
  }
  __builtin_memset(tail + s._len, 0, padding_size);
  _buf.set_len(_buf.len() + aligned_size);

  _cnt += 1;
  return {};
}

auto StrSet::iter() const -> Iter {
  return Iter{{}, _buf.as_slice()};
}

auto StrSet::Iter::next_blk() -> BStr {
  const auto blks = Slice{(const Block*)_buf._ptr, _buf._len / sizeof(Block)};

  if (blks._len == 0) {
    return {nullptr, 0};
  }

  auto is_tail_blk = [](Block blk) -> bool {
    auto pb = (const u8*)&blk;
    return pb[sizeof(Block) - 1] == 0;
  };

  auto cnt = usize{1};
  for (; cnt < blks._len; cnt++) {
    if (is_tail_blk(blks[cnt - 1])) {
      break;
    }
  }

  auto [s0, ss] = blks.split_at(cnt);
  _buf = Slice{(const char*)ss._ptr, ss._len * sizeof(Block)};

  return BStr{s0._ptr, s0._len};
}

auto StrSet::Iter::next() -> Option<Str> {
  const auto blk_str = this->next_blk();
  if (!blk_str) {
    return None{};
  }
  return blk_str.as_str();
}

}  // namespace sfc::collections
