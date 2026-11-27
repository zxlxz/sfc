#include "sfc/io/buf.h"

namespace sfc::io {

namespace detail {
inline auto memchr(Slice<const u8> buf, u8 byte) -> Option<usize> {
  const auto ptr = (const u8*)__builtin_memchr(buf._ptr, byte, buf._len);
  if (ptr == nullptr) {
    return {};
  }
  return usize(ptr - buf._ptr);
}
}  // namespace detail

auto BufReader::capacity() const -> usize {
  return _buf._len;
}

auto BufReader::has_data_left() const -> bool {
  return _end > _start;
}

auto BufReader::buffer() const -> Slice<const u8> {
  return _buf[{_start, _end}];
}

void BufReader::backshift() {
  if (_start == 0) {
    return;
  }
  ptr::copy(_buf._ptr + _start, _buf._ptr, _end - _start);
  _end -= _start;
  _start = 0;
}

void BufReader::discard_buffer() {
  _start = 0;
  _end = 0;
}

void BufReader::consume(usize amount) {
  if (amount > _end - _start) {
    amount = _end - _start;
  }
  _start += amount;
}

auto BufReader::fill_buf() -> Result<Slice<const u8>> {
  if (!this->has_data_left()) {
    const auto nread = _TRY(_inn.read(_buf));
    _start = 0;
    _end = nread;
  }
  return {this->buffer()};
}

auto BufReader::skip_until(u8 byte) -> Result<usize> {
  auto nread = usize{0};
  while (true) {
    const auto available = _TRY(this->fill_buf());
    const auto position = detail::memchr(available, byte);
    const auto used = position ? *position + 1 : available.len();
    this->consume(used);
    nread += used;

    if (position || used == 0) {
      break;
    }
  }
  return {nread};
}

auto BufReader::read(Slice<u8> buf) -> Result<usize> {
  if (!this->has_data_left() && buf.len() >= this->capacity()) {
    this->discard_buffer();
    return _inn.read(buf);
  }

  auto rem = _TRY(this->fill_buf());
  const auto nread = rem.read(buf).unwrap_or(0);
  this->consume(nread);
  return {nread};
}

auto BufReader::read_until(u8 byte, List<u8>& buf) -> Result<usize> {
  auto nread = usize{0};
  while (true) {
    const auto available = _TRY(this->fill_buf());
    const auto position = detail::memchr(available, byte);
    const auto used = position ? *position + 1 : available.len();
    buf.extend_from_slice(available[{0, used}]);
    this->consume(used);
    nread += used;

    if (position || used == 0) {
      break;
    }
  }
  return {nread};
}

auto BufReader::read_line(String& buf) -> Result<usize> {
  return this->read_until('\n', buf.as_mut_list());
}

auto BufWriter::capacity() const -> usize {
  return _buf.len();
}

auto BufWriter::buffer() const -> Slice<const u8> {
  return _buf[{0, _end}];
}

auto BufWriter::spare_capacity_mut() -> Slice<u8> {
  return _buf[{_end, _buf._len}];
}

auto BufWriter::write(Slice<const u8> buf) -> Result<usize> {
  if (buf.is_empty()) {
    return usize{0};
  }

  // 1. if not enough spare capacity, try to flush
  if (auto spare_buf = this->spare_capacity_mut(); buf.len() > spare_buf.len()) {
    if (_end != 0) {
      _TRY(this->flush());  // after flush, expect `_end == 0`
    }
  }

  // 2. fast path: the buffer has enough spare capacity to write the data
  if (auto spare_buf = this->spare_capacity_mut(); buf.len() <= spare_buf.len()) {
    const auto nwrite = spare_buf.write(buf).unwrap();
    _end += nwrite;
    return {nwrite};
  }

  if (_end != 0) {
    panic::panic_fmt({"BufWriter::write: expected buffer to be empty after flush"});
  }

  // 4. slow path: write directly to the underlying writer
  return _inn.write(buf);
}

auto BufWriter::flush() -> Result<> {
  // call inn.flush() if the buffer is empty
  if (_end == 0) {
    return _inn.flush();
  }

  while (_end != 0) {
    const auto nwrite = _TRY(_inn.write(_buf[{0, _end}]));
    if (nwrite == 0 || nwrite > _end) {
      return io::Error::UnexpectedEof;
    }

    // shift the remaining data to the beginning of the buffer
    ptr::copy(_buf._ptr + nwrite, _buf._ptr, _end - nwrite);
    _end -= nwrite;
  }

  return Ok{};
}

}  // namespace sfc::io
