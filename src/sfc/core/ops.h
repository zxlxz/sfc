#pragma once

#include "sfc/core/num.h"

namespace sfc::ops {

template <class T>
auto declval() -> T;

template <class T, T... I>
struct Ints {};

template <u32... I>
using Idxs = Ints<u32, I...>;

#if __has_builtin(__make_integer_seq)
template <u32 N>
using seq_t = __make_integer_seq<Ints, decltype(N), N>;
#else
template <u32 N>
using seq_t = Idxs<__integer_pack(N)...>;
#endif

template <u32 I>
struct Idx {
  static constexpr auto VALUE = I;

  static auto operator[](auto&& obj) -> auto& {
    static_assert(I < 16, "field index out of range");
    if constexpr (I == 0) return obj._0;
    if constexpr (I == 1) return obj._1;
    if constexpr (I == 2) return obj._2;
    if constexpr (I == 3) return obj._3;
    if constexpr (I == 4) return obj._4;
    if constexpr (I == 5) return obj._5;
    if constexpr (I == 6) return obj._6;
    if constexpr (I == 7) return obj._7;
    if constexpr (I == 8) return obj._8;
    if constexpr (I == 9) return obj._9;
    if constexpr (I == 10) return obj._10;
    if constexpr (I == 11) return obj._11;
    if constexpr (I == 12) return obj._12;
    if constexpr (I == 13) return obj._13;
    if constexpr (I == 14) return obj._14;
    if constexpr (I == 15) return obj._15;
  }
};

template <u32 N>
constexpr void for_each(auto&& f) {
  auto g = [&]<u32... I>(Idxs<I...>) { (f(Idx<I>{}), ...); };
  g(seq_t<N>{});
}

template <u32 N, class B>
constexpr auto reduce(B init, auto&& f) -> B {
  auto accum = init;
  auto g = [&](auto J) { accum = f(accum, J); };
  auto h = [&]<u32... J>(Idxs<J...>) { (g(Idx<J>{}), ...); };
  return h(seq_t<N>{}), accum;
}

template <class F>
struct tap {
  F _op;

  template <class T>
  friend auto operator|(T val, const tap& self) -> T {
    self._op(val);
    return (T&&)val;
  }
};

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
