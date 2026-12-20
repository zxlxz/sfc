#include "sfc/fs.h"
#include "sfc/test.h"

namespace sfc::fs::path {

SFC_TEST(file_name) {
  test::assert_eq(Path{"/usr/bin"}.file_name(), "bin");
  test::assert_eq(Path{"tmp/foo.txt"}.file_name(), "foo.txt");

  test::assert_eq(Path{"foo.txt/."}.file_name(), "");
  test::assert_eq(Path{"foo.txt/.."}.file_name(), "");
  test::assert_eq(Path{"foo.txt/.//"}.file_name(), "");
  test::assert_eq(Path{"/"}.file_name(), "");
}

SFC_TEST(file_stem) {
  test::assert_eq(Path{"foo.cc"}.file_stem(), "foo");
  test::assert_eq(Path{"foo.tar.gz"}.file_stem(), "foo.tar");
}

SFC_TEST(extension) {
  test::assert_eq(Path{"foo.cc"}.extension(), "cc");
  test::assert_eq(Path{"foo.tar.gz"}.extension(), "gz");
}

SFC_TEST(parrent) {
  test::assert_eq(Path{"/"}.parent(), Path{""});
  test::assert_eq(Path{"/foo"}.parent(), Path{"/"});
  test::assert_eq(Path{"/foo/"}.parent(), Path{"/"});
  test::assert_eq(Path{"/foo/bar"}.parent(), Path{"/foo"});
  test::assert_eq(Path{"/foo/bar/"}.parent(), Path{"/foo"});

  test::assert_eq(Path{"foo"}.parent(), Path{""});
}

SFC_TEST(is_absolute) {
  test::assert_eq(Path{"/usr/bin"}.is_absolute(), true);

  test::assert_eq(Path{"tmp/foo.txt"}.is_absolute(), false);
  test::assert_eq(Path{"foo.txt/."}.is_absolute(), false);
  test::assert_eq(Path{"foo.txt/.//"}.is_absolute(), false);
}

SFC_TEST(is_relative) {
  test::assert_eq(Path{"/usr/bin"}.is_relative(), false);

  test::assert_eq(Path{"tmp/foo.txt"}.is_relative(), true);
  test::assert_eq(Path{"foo.txt/."}.is_relative(), true);
  test::assert_eq(Path{"foo.txt/.//"}.is_relative(), true);
}

}  // namespace sfc::fs::path
