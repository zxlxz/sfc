#include "sfc/ffi/cstr.h"

#include "sfc/test.h"

namespace sfc::ffi::test {

SFC_TEST(cstr_from_str) {
  const auto empty = CString::from_str(Str{});
  sfc::assert_eq(Str{empty.as_ptr()}, Str{});

  const auto value = CString::from_str(Str{"hello"});
  sfc::assert_eq(Str{value.as_ptr()}, Str{"hello"});
}

SFC_TEST(cstr_move) {
  auto value = CString::from_str(Str{"hello"});
  auto moved = mem::move(value);
  sfc::assert_eq(Str{moved.as_ptr()}, Str{"hello"});
  sfc::assert_eq(Str{value.as_ptr()}, Str{});

  auto assigned = CString::from_str(Str{"old"});
  assigned = mem::move(moved);
  sfc::assert_eq(Str{assigned.as_ptr()}, Str{"hello"});
  sfc::assert_eq(Str{moved.as_ptr()}, Str{"old"});
}

}  // namespace sfc::ffi::test
