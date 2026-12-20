#include "sfc/ffi/library.h"
#include "sfc/test.h"

namespace sfc::ffi {

#ifdef _WIN32
SFC_TEST(library_win32) {
  auto lib = ffi::Library::load("kernel32.dll");
  test::assert_eq(lib.is_some(), true);

  u32 (*_GetTickCount)();
  lib->bind(_GetTickCount, "GetTickCount");
  test::assert_eq(_GetTickCount != nullptr, true);

  const auto ret = _GetTickCount();
  test::assert_eq(ret != 0, true);
}
#endif

#ifdef __linux__
SFC_TEST(library_linux) {
  auto lib = ffi::Library::load("libc.so.6");
  test::assert_eq(lib.is_some(), true);

  i32 (*_getpid)();
  lib->bind(_getpid, "getpid");
  test::assert_eq(_getpid != nullptr, true);

  const auto ret = _getpid();
  test::assert_eq(ret > 0, true);
}
#endif

#ifdef __APPLE__
SFC_TEST(library_apple) {
  auto lib = ffi::Library::load("/usr/lib/libSystem.B.dylib");
  test::assert_eq(lib.is_some(), true);

  i32 (*_getpid)();
  lib->bind(_getpid, "getpid");
  test::assert_eq(_getpid != nullptr, true);

  const auto ret = _getpid();
  test::assert_eq(ret > 0, true);
}
#endif

}  // namespace sfc::ffi
