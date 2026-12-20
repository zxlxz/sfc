#include "sfc/test.h"
#include "sfc/core/reflect.h"

namespace sfc::reflect {

SFC_TEST(type_name) {
  test::assert_eq(reflect::type_name<int>(), "int");
  test::assert_eq(reflect::type_name<Str>(), "sfc::str::Str");
  test::assert_eq(reflect::type_name<Option<int>>(), "sfc::option::Option<int>");
}

enum class E { A, B, C };
SFC_TEST(value_name) {
  test::assert_eq(reflect::value_name<E::A>(), "A");
  test::assert_eq(reflect::value_name<E::B>(), "B");
  test::assert_eq(reflect::value_name<E::C>(), "C");
}

}  // namespace sfc::reflect
