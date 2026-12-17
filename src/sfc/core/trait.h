#pragma once

#include "sfc/core/mod.h"

namespace sfc::trait {

template <class U>
struct type_t {
  using T = U;
};

template <class T>
using arg_t = typename type_t<T>::T;

template <class T, class U>
concept same_ = __is_same(T, U);

template <class T>
concept enum_ = __is_enum(T);

template <class T>
concept class_ = __is_class(T);

template <class T>
concept array_ = __is_array(T);

template <class T>
concept const_ = __is_same(T, const T);

template <class T, class U>
concept not_ = !__is_same(T, U);

template <class T, class... U>
concept any_ = (__is_same(T, U) || ...);

template <class T>
concept sint_ = any_<T, signed char, short, int, long, long long>;

template <class T>
concept uint_ =
    any_<T, unsigned char, unsigned short, unsigned int, unsigned long, unsigned long long>;

template <class T>
concept flt_ = any_<T, float, double>;

template <class T>
concept int_ = sint_<T> || uint_<T>;

template <class T>
concept num_ = int_<T> || flt_<T>;

template <class T>
concept tv_copy_ = __is_trivially_copyable(T);

#if __has_builtin(__is_trivially_destructible)
template <class T>
concept tv_drop_ = __is_trivially_destructible(T);
#else
template <class T>
concept tv_drop_ = __has_trivial_destructor(T);
#endif

}  // namespace sfc::trait

namespace sfc {
using trait::type_t;
using trait::arg_t;

using trait::same_;
using trait::enum_;
using trait::class_;

using trait::tv_copy_;
using trait::tv_drop_;

using trait::int_;
using trait::sint_;
using trait::uint_;
using trait::flt_;
}  // namespace sfc
