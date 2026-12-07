#pragma once

#include "sfc/core.h"

namespace sfc::ffi {

class Library {
  struct Inn {
    void* _handle{nullptr};
  };
  Inn _inn{};

 public:
  Library(Inn inn) noexcept;
  ~Library();
  Library(Library&& other) noexcept;
  Library& operator=(Library&& other) noexcept;

  static auto load(Str path) -> Option<Library>;

 public:
  auto get_symbol(Str name) const -> void*;

  template <class F>
  void bind(F*& func, Str name) {
    const auto symbol = this->get_symbol(name);
    func = (F*)(symbol);
  }
};

}  // namespace sfc::ffi
