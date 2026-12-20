#include "sfc/test.h"
#include "sfc/fs.h"
#include "sfc/env.h"

namespace sfc::fs {

SFC_TEST(read_write) {
  const auto file_path = Str{"test_file.txt"};

  // create, write
  {
    auto file_res = File::create(file_path);
    test::assert_eq(file_res.is_ok(), true);
    auto file = mem::move(file_res).unwrap();
    (void)file.write_str("hello world");
  }

  // open, read
  {
    auto file_res = File::open(file_path);
    test::assert_eq(file_res.is_ok(), true);
    auto file = mem::move(file_res).unwrap();

    auto read_content = String::new_();
    auto read_res = file.read_to_string(read_content);
    test::assert_eq(read_res.is_ok(), true);
    test::assert_eq(read_content.as_str(), Str{"hello world"});
  }

  // remove file
  fs::remove_file(file_path).unwrap();
}

}  // namespace sfc::fs
