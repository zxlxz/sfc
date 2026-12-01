#pragma once

#include "sfc/core/num.h"

namespace sfc::ops {

template <class T>
auto declval() -> T;

template <class T, T... I>
struct Ints {};

template <u32... I>
using Idxs = Ints<u32, I...>;

template <u32 N>
constexpr auto seq() {
#if __has_builtin(__make_integer_seq)
  return __make_integer_seq<Ints, decltype(N), N>{};
#else
  return Idxs<__integer_pack(N)...>{};
#endif
}

template <class>
struct Fn;

template <class R, class... T>
struct Fn<R(T...)> {
  using pfn_t = R (*)(T...);
  using mfn_t = R (*)(void*, T&&...);

  void* _self;
  union {
    pfn_t _pfn;
    mfn_t _mfn;
  };

  template <class X>
  static constexpr auto kCall = [](void* p, T&&... t) -> R { return (*(const X*)p)((T&&)t...); };

  template <class X>
  static constexpr auto kCallMut = [](void* p, T&&... t) -> R { return (*(X*)p)((T&&)t...); };

 public:
  Fn(pfn_t pf) : _self{nullptr}, _pfn{pf} {}

  template <class X>
  Fn(const X& x, mfn_t mf = Fn::kCall<X>) : _self{const_cast<X*>(&x)}, _mfn{mf} {}

  template <class X>
  Fn(X& x, mfn_t mf = Fn::kCallMut<X>) : _self{&x}, _mfn{mf} {}

 public:
  auto operator()(T... t) const -> R {
    return _self ? _mfn(_self, (T&&)t...) : _pfn((T&&)t...);
  }
};

template <class F, class... A>
using FnOut = decltype(declval<F>()(declval<A>()...));

}  // namespace sfc::ops

namespace sfc {
using ops::FnOut;
using ops::Ints;
using ops::Idxs;
}  // namespace sfc
