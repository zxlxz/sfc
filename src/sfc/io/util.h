
#pragma once

#include "sfc/io/mod.h"

namespace sfc::io {

class Take : public IRead {
  Read _inn;
  u64 _len;
  u64 _limit;

 public:
  Take(auto& inn, u64 limit) : _inn{inn}, _len{limit}, _limit{limit} {}

 public:
  auto limit() const -> u64;
  auto position() const -> u64;
  void set_limit(u64 limit);

  auto read(Slice<u8> buf) -> Result<usize>;
};

}  // namespace sfc::io
