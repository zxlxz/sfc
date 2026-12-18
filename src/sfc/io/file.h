#pragma once

#include "sfc/io/mod.h"
#include "sfc/io/util.h"

namespace sfc::io {

#ifdef _WIN32
using RawFd = void*;
constexpr RawFd kInvalidFd = nullptr;
#else
using RawFd = int;
constexpr RawFd kInvalidFd = -1;
#endif

struct File {
  RawFd _fd = kInvalidFd;

 public:
  explicit File(RawFd fd = kInvalidFd) noexcept;
  ~File() noexcept;

  File(File&& other) noexcept;
  auto operator=(File&& other) noexcept -> File&;

 public:
  auto close() noexcept -> io::Result<>;
  auto read(Slice<u8> buf) noexcept -> io::Result<usize>;
  auto write(Slice<const u8> buf) noexcept -> io::Result<usize>;
  auto flush() noexcept -> io::Result<>;
  auto seek(SeekFrom pos) noexcept -> io::Result<u64>;

 public:
  auto is_terminal() const noexcept -> bool;
};

auto last_os_error() noexcept -> Error;

}  // namespace sfc::io
