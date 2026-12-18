#include "sfc/io/util.h"
#include "sfc/io/buf.h"

namespace sfc::io {

auto Take::limit() const -> u64 {
  return _limit;
}

auto Take::position() const -> u64 {
  return _limit - _len;
}

void Take::set_limit(u64 limit) {
  _len = limit;
  _limit = limit;
}

auto Take::read(Slice<u8> buf) -> Result<usize> {
  if (_len == 0) {
    return Ok{usize{0}};
  }

  const auto max_len = _len < u64(buf.len()) ? usize(_len) : buf.len();
  const auto cnt = _TRY(_inn.read(buf[{0, max_len}]));
  _len -= u64(cnt);
  return Ok{cnt};
}

}  // namespace sfc::io
