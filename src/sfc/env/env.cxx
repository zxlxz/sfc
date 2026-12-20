#include "sfc/env.h"

#include "sfc/test.h"

namespace sfc::env {

SFC_TEST(var) {
#ifdef _WIN32
  test::assert_eq(env::var("OS"), "Windows_NT");
#else
  test::assert_ne(env::var("HOME"), "");
#endif
}

SFC_TEST(set_var) {
  const auto key = Str{"SFC_TEST_ENV_VAR"};
  const auto val = Str{"test_value"};

  test::assert_eq(env::set_var(key, val), true);
  test::assert_eq(env::var(key), val);

  test::assert_eq(env::remove_var(key), true);
  test::assert_eq(env::var(key), "");
}

SFC_TEST(current_dir) {
  const auto cwd = env::current_dir();
  test::assert_ne(cwd.as_str(), "");

  test::assert_eq(env::set_current_dir(*cwd), true);
  test::assert_eq(env::current_dir().as_str(), cwd.as_str());
}

SFC_TEST(home_dir) {
  const auto home = env::home_dir();
  test::assert_ne(home.as_str(), "");
}

}  // namespace sfc::env
