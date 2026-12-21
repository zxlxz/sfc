#include "sfc/test.h"
#include "sfc/io/stdio.h"

namespace sfc::io {

SFC_TEST(stdout) {
  auto out = Stdout();
  out.write_str("  stdout test\n");
  out.flush();
}

SFC_TEST(stderr) {
  auto out = Stderr();
  out.write_str("  stderr test\n");
  out.flush();
}

SFC_TEST(println) {
  println("arg0: ");
  println("arg1: {}", 1);
  println("arg2: {}, {}", 1, 2);
}

}  // namespace sfc::io
