#include "sfc/ffi/library.h"
#include "sfc/test.h"

namespace sfc::ffi::test {

#ifdef _WIN32
SFC_TEST(library_win32) {
  auto lib = ffi::Library::load("kernel32.dll");
  sfc::assert_eq(lib.is_some(), true);

  u32 (*_GetTickCount)();
  lib->bind(_GetTickCount, "GetTickCount");
  sfc::assert_eq(_GetTickCount != nullptr, true);

  const auto ret = _GetTickCount();
  sfc::assert_eq(ret != 0, true);
}
#endif

#ifdef __linux__
SFC_TEST(library_linux) {
  auto lib = ffi::Library::load("libc.so.6");
  sfc::assert_eq(lib.is_some(), true);

  i32 (*_getpid)();
  lib->bind(_getpid, "getpid");
  sfc::assert_eq(_getpid != nullptr, true);

  const auto ret = _getpid();
  sfc::assert_eq(ret > 0, true);
}
#endif

#ifdef __APPLE__
SFC_TEST(library_apple) {
  auto lib = ffi::Library::load("/usr/lib/libSystem.B.dylib");
  sfc::assert_eq(lib.is_some(), true);

  i32 (*_getpid)();
  lib->bind(_getpid, "getpid");
  sfc::assert_eq(_getpid != nullptr, true);

  const auto ret = _getpid();
  sfc::assert_eq(ret > 0, true);
}
#endif

}  // namespace sfc::ffi::test
