#include "sfc/test.h"
#include "sfc/io/buf.h"

namespace sfc::io {

SFC_TEST(buf_read) {
  u8 buf[256];

  auto src = Str{"0123456789"}.as_bytes();
  auto buf_read = BufReader::new_(src, buf);

  // read
  {
    u8 tmp[4] = {};
    test::assert_eq(buf_read.read(tmp).ok(), Option{4UZ});
    test::assert_eq(Str::from_utf8(tmp), "0123");

    test::assert_eq(buf_read.read(tmp).ok(), Option{4UZ});
    test::assert_eq(Str::from_utf8(tmp), "4567");

    test::assert_eq(buf_read.read(tmp).ok(), Option{2UZ});
    test::assert_eq(Str::from_utf8({tmp, 2}), "89");
  }
}

SFC_TEST(buf_write) {
  u8 buf[256];

  auto dst = List<u8>::with_capacity(256);
  auto writer = BufWriter::new_(dst, buf);

  test::assert_eq(writer.write_str("0123").err(), None{});
  test::assert_eq(dst.len(), 0U);

  test::assert_eq(writer.flush().err(), None{});
  test::assert_eq(Str::from_utf8(dst.as_slice()), "0123");

  test::assert_eq(writer.write(Str{"4567"}.as_bytes()).ok(), Option{4UZ});
  test::assert_eq(writer.flush().err(), None{});
  test::assert_eq(Str::from_utf8(dst.as_slice()), "01234567");

  test::assert_eq(writer.flush().err(), None{});
  test::assert_eq(Str::from_utf8(dst.as_slice()), "01234567");
}

}  // namespace sfc::io
