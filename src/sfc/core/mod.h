#pragma once

#ifdef __clang__
#pragma clang diagnostic ignored "-Wc++26-extensions"
#pragma clang diagnostic ignored "-Wgnu-statement-expression"
#endif

#if defined(__clang__) && defined(_WIN32)
#define no_unique_address msvc::no_unique_address
#endif

namespace sfc {

using i8 = signed char;
using i16 = short;
using i32 = int;

using u8 = unsigned char;
using u16 = unsigned short;
using u32 = unsigned int;

#ifdef _WIN32
using i64 = long long;
using u64 = unsigned long long;
#else
using i64 = long;
using u64 = unsigned long;
#endif

using isize = decltype("" - "");
using usize = decltype(sizeof(0));

using f32 = float;
using f64 = double;

using cstr_t = const char*;

using nullptr_t = decltype(nullptr);

struct Unit {
  auto operator==(const Unit&) const noexcept {
    return true;
  }

  void fmt(auto& f) const {
    f.write_str("()");
  }
};

namespace str {
struct Str;
}

namespace fmt {
struct Formatter;
}

namespace slice {
template <class T>
struct Slice;
}

namespace option {
template <class T>
class Option;
}

namespace result {
template <class T, class E>
class Result;
}

}  // namespace sfc

template <class T>
inline void* operator new([[maybe_unused]] sfc::usize size, T* p) noexcept {
  return p;
}
