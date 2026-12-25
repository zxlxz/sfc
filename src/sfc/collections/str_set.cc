#include "str_set.h"

namespace sfc::collections {

namespace {

// FNV-1a (32-bit), keeping only the low byte.
auto str_hash(Str s) -> u8 {
  auto h = u32{2166136261U};
  for (usize i = 0; i < s._len; ++i) {
    h ^= u8(s._ptr[i]);
    h *= 16777619U;
  }
  return u8(h & 0xFF);
}

// View of one block in the table; `data` points into the table buffer.
struct StrBlk {
  static constexpr usize kHeadLen = 2;  // u8 len, u8 hash

  u8 len;
  u8 hash;
  const u8* data;

 public:
  static auto from_raw(const u8* p) -> StrBlk {
    return StrBlk{u8(p[0]), u8(p[1]), p + kHeadLen};
  }

  static auto from_str(Str s) -> StrBlk {
    const auto n = u8(s._len);
    const auto h = str_hash(s);
    return StrBlk{n, h, (const u8*)s._ptr};
  }

 public:
  auto size() const -> usize {
    const auto n = sizeof(len) + sizeof(hash) + usize(len);
    return n + (n & 0x1);
  }

  auto as_str() const -> Str {
    return Str{(const char*)data, len};
  }

  auto operator==(const StrBlk& other) const -> bool {
    if (hash != other.hash || len != other.len) {
      return false;
    }
    return len == 0 || __builtin_memcmp(data, other.data, len) == 0;
  }

  void fill(u8* dst) const {
    dst[0] = len;
    dst[1] = hash;
    if (len > 0) {
      __builtin_memcpy(dst + kHeadLen, data, len);
    }
    if (len & 1) {
      dst[kHeadLen + len] = 0;
    }
  }
};

}  // namespace

StrSet::StrSet(List<u8> buf, usize cnt) noexcept : _buf{mem::move(buf)}, _cnt{cnt} {}

StrSet::~StrSet() = default;

StrSet::StrSet(StrSet&& other) noexcept
    : _buf{mem::move(other._buf)}, _cnt{mem::take(other._cnt)} {}

StrSet& StrSet::operator=(StrSet&& other) noexcept {
  mem::swap(*this, other);
  return *this;
}

auto StrSet::new_() -> StrSet {
  return StrSet{List<u8>{}, 0};
}

auto StrSet::len() const -> usize {
  return _cnt;
}

auto StrSet::with_capacity(usize capacity) -> StrSet {
  const auto buf_cap = num::saturating_mul(capacity, kAvgLen);
  return StrSet{List<u8>::with_capacity(buf_cap), 0};
}

void StrSet::reserve(usize add_cnt) {
  const auto buf_add = num::saturating_mul(add_cnt, kAvgLen);
  _buf.reserve(buf_add);
}

auto StrSet::search(Str s) const -> Option<usize> {
  if (s._len > kMaxLen) {
    return {};
  }

  const auto sblk = StrBlk::from_str(s);
  const auto* base = _buf.as_ptr();
  const auto total = _buf.len();

  auto off = usize{0};
  auto idx = usize{0};
  while (off < total) {
    const auto blk = StrBlk::from_raw(base + off);
    if (blk == sblk) {
      return idx;
    }
    off += blk.size();
    idx += 1;
  }

  return {};
}

auto StrSet::insert(Str s) -> usize {
  if (s._len > kMaxLen) {
    panic::panic_fmt({"StrSet::insert: key.len(={}) exceeds max len(={})", s._len, kMaxLen});
  }
  if (const auto pos = this->search(s)) {
    return *pos;
  }

  const auto blk = StrBlk::from_str(s);
  const auto size = blk.size();
  _buf.reserve(size);
  blk.fill(_buf.as_mut_ptr() + _buf.len());
  _buf.set_len(_buf.len() + size);

  const auto uid = _cnt;
  _cnt += 1;
  return uid;
}

auto StrSet::iter() const -> Iter {
  return Iter{{}, _buf.as_slice()};
}

auto StrSet::Iter::next() -> Option<Str> {
  if (_buf._len == 0) {
    return {};
  }

  const auto blk = StrBlk::from_raw(_buf._ptr);
  const auto size = blk.size();

  _buf = Slice{_buf._ptr + size, _buf._len - size};
  return blk.as_str();
}

}  // namespace sfc::collections
