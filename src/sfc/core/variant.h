#pragma once

#include "sfc/core/option.h"
#include "sfc/core/fmts.h"

namespace sfc::variant {

template <class... T>
struct Union;

// clang-format off
#define _UNION_FUNCS  \
  constexpr Union() {}  \
  constexpr ~Union() {}

template<>
struct Union<> { };

template <class A>
struct Union<A>{ union{A _0;}; _UNION_FUNCS };

template <class A, class B>
struct Union<A, B>{ union{A _0; B _1;}; _UNION_FUNCS };

template <class A, class B, class C>
struct Union<A, B, C> { union{A _0; B _1; C _2;}; _UNION_FUNCS };

template <class A, class B, class C, class D>
struct Union<A, B, C, D> { union{A _0; B _1; C _2; D _3;}; _UNION_FUNCS };

template <class A, class B, class C, class D, class E>
struct Union<A, B, C, D, E> { union{A _0; B _1; C _2; D _3; E _4;}; _UNION_FUNCS };

template <class A, class B, class C, class D, class E, class F>
struct Union<A, B, C, D, E, F> { union{A _0; B _1; C _2; D _3; E _4; F _5;}; _UNION_FUNCS };

template <class A, class B, class C, class D, class E, class F, class G>
struct Union<A, B, C, D, E, F, G> { union{A _0; B _1; C _2; D _3; E _4; F _5; G _6;}; _UNION_FUNCS };

template <class A, class B, class C, class D, class E, class F, class G, class H>
struct Union<A, B, C, D, E, F, G, H> { union{A _0; B _1; C _2; D _3; E _4; F _5; G _6; H _7;}; _UNION_FUNCS };

template <class A, class B, class C, class D, class E, class F, class G, class H, class I>
struct Union<A, B, C, D, E, F, G, H, I> { union{A _0; B _1; C _2; D _3; E _4; F _5; G _6; H _7; I _8;}; _UNION_FUNCS };

template<class A, class B, class C, class D, class E, class F, class G, class H, class I, class J>
struct Union<A, B, C, D, E, F, G, H, I, J> { union{A _0; B _1; C _2; D _3; E _4; F _5; G _6; H _7; I _8; J _9;}; _UNION_FUNCS };

template<class A, class B, class C, class D, class E, class F, class G, class H, class I, class J, class K>
struct Union<A, B, C, D, E, F, G, H, I, J, K> { union{A _0; B _1; C _2; D _3; E _4; F _5; G _6; H _7; I _8; J _9; K _10;}; _UNION_FUNCS };

template<class A, class B, class C, class D, class E, class F, class G, class H, class I, class J, class K, class L>
struct Union<A, B, C, D, E, F, G, H, I, J, K, L> { union{A _0; B _1; C _2; D _3; E _4; F _5; G _6; H _7; I _8; J _9; K _10; L _11;}; _UNION_FUNCS };

template<class A, class B, class C, class D, class E, class F, class G, class H, class I, class J, class K, class L, class M>
struct Union<A, B, C, D, E, F, G, H, I, J, K, L, M> { union{A _0; B _1; C _2; D _3; E _4; F _5; G _6; H _7; I _8; J _9; K _10; L _11; M _12;}; _UNION_FUNCS };

template<class A, class B, class C, class D, class E, class F, class G, class H, class I, class J, class K, class L, class M, class N>
struct Union<A, B, C, D, E, F, G, H, I, J, K, L, M, N> { union{A _0; B _1; C _2; D _3; E _4; F _5; G _6; H _7; I _8; J _9; K _10; L _11; M _12; N _13;}; _UNION_FUNCS };

template<class A, class B, class C, class D, class E, class F, class G, class H, class I, class J, class K, class L, class M, class N, class O>
struct Union<A, B, C, D, E, F, G, H, I, J, K, L, M, N, O> { union{A _0; B _1; C _2; D _3; E _4; F _5; G _6; H _7; I _8; J _9; K _10; L _11; M _12; N _13; O _14;}; _UNION_FUNCS };

template<class A, class B, class C, class D, class E, class F, class G, class H, class I, class J, class K, class L, class M, class N, class O, class P>
struct Union<A, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P> { union{A _0; B _1; C _2; D _3; E _4; F _5; G _6; H _7; I _8; J _9; K _10; L _11; M _12; N _13; O _14; P _15;}; _UNION_FUNCS };
// clang-format on

#undef _UNION_IMPL

template <class... T>
class Variant {
  static constexpr u32 N = sizeof...(T);
  using Inn = Union<T...>;

  u8 _tag;
  Inn _inn;

 public:
  template <trait::any_<T...> U>
  explicit Variant(U arg) noexcept {
    constexpr auto I = ops::Idx<type_id<U>()>{};
    ptr::write(&I[_inn], mem::move(arg));
    _tag = u8(I.VALUE);
  }

  ~Variant() {
    this->map_mut([&](auto& x) { mem::drop(x); });
  }

  Variant(Variant&& other) noexcept : _tag{other._tag} {
    Variant::imap(_tag, [&](auto I) { ptr::write(&I[_inn], mem::move(I[other._inn])); });
  }

  Variant& operator=(Variant&& other) noexcept {
    mem::swap(*this, other);
    return *this;
  }

 public:
  template <class U>
  auto is() const noexcept -> bool {
    constexpr auto I = ops::Idx<type_id<U>()>{};
    return _tag == I.VALUE;
  }

  template <class U>
  auto as() const noexcept -> Option<const U&> {
    constexpr auto I = ops::Idx<type_id<U>()>{};
    if (_tag != I.VALUE) return {};
    return I[_inn];
  }

  template <class U>
  auto as_mut() noexcept -> Option<U&> {
    constexpr auto I = ops::Idx<type_id<U>()>{};
    if (_tag != I.VALUE) return {};
    return I[_inn];
  }

 public:
  void map(auto&& f) const {
    Variant::imap(_tag, [&](auto I) { f(I[_inn]); });
  }

  void map_mut(auto&& f) {
    Variant::imap(_tag, [&](auto I) { f(I[_inn]); });
  }

  void fmt(auto& f) const {
    this->map([&](const auto& x) { fmt::Display::fmt(x, f); });
  }

 private:
  template <class U>
  static consteval auto type_id() {
    const bool matches[] = {trait::same_<U, T>...};
    for (auto i = 0U; i < N; ++i) {
      if (matches[i]) return i;
    }
    throw "Type U is not one of the variant types";
  }

  static void imap(u32 idx, auto&& f) {
    switch (idx) {
        // clang-format off
      case 0:  if constexpr(0  < N) f(ops::Idx<0>{}); break;
      case 1:  if constexpr(1  < N) f(ops::Idx<1>{}); break;
      case 2:  if constexpr(2  < N) f(ops::Idx<2>{}); break;
      case 3:  if constexpr(3  < N) f(ops::Idx<3>{}); break;
      case 4:  if constexpr(4  < N) f(ops::Idx<4>{}); break;
      case 5:  if constexpr(5  < N) f(ops::Idx<5>{}); break;
      case 6:  if constexpr(6  < N) f(ops::Idx<6>{}); break;
      case 7:  if constexpr(7  < N) f(ops::Idx<7>{}); break;
      case 8:  if constexpr(8  < N) f(ops::Idx<8>{}); break;
      case 9:  if constexpr(9  < N) f(ops::Idx<9>{}); break;
      case 10: if constexpr(10 < N) f(ops::Idx<10>{}); break;
      case 11: if constexpr(11 < N) f(ops::Idx<11>{}); break;
      case 12: if constexpr(12 < N) f(ops::Idx<12>{}); break;
      case 13: if constexpr(13 < N) f(ops::Idx<13>{}); break;
      case 14: if constexpr(14 < N) f(ops::Idx<14>{}); break;
      case 15: if constexpr(15 < N) f(ops::Idx<15>{}); break;
      default: break;
        // clang-format on
    }
  }
};

}  // namespace sfc::variant

namespace sfc {
using variant::Variant;
}  // namespace sfc
