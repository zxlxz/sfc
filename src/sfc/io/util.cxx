#include "sfc/test.h"
#include "sfc/io/buf.h"
#include "sfc/io/util.h"

namespace sfc::io {

SFC_TEST(take_read) {
  auto src = Str{"0123456789"}.as_bytes();
  auto take = Take{src, 6};

  test::assert_eq(take.limit(), u64{6});
  test::assert_eq(take.position(), u64{0});

  u8 buf[4] = {};
  test::assert_eq(take.read(buf).ok(), Option{4UZ});
  test::assert_eq(Str::from_utf8(buf), "0123");
  test::assert_eq(take.position(), u64{4});

  test::assert_eq(take.read(buf).ok(), Option{2UZ});
  test::assert_eq(Str::from_utf8({buf, 2}), "45");
  test::assert_eq(take.position(), u64{6});

  test::assert_eq(take.read(buf).ok(), Option{0UZ});
  test::assert_eq(take.position(), u64{6});
}

SFC_TEST(take_read_exact) {
  auto src = Str{"0123456789"}.as_bytes();
  auto take = Take{src, 4};

  u8 buf[8] = {};
  test::assert_eq(take.read_exact({buf, 4}).err(), None{});
  test::assert_eq(Str::from_utf8({buf, 4}), "0123");

  test::assert_eq(take.read_exact(buf).err(), Option{io::Error::UnexpectedEof});
}

SFC_TEST(take_read_to_end) {
  auto src = Str{"0123456789"}.as_bytes();
  auto take = Take{src, 100};

  auto buf = List<u8>{};
  test::assert_eq(take.read_to_end(buf).ok(), Option{10UZ});
  test::assert_eq(Str::from_utf8(buf.as_slice()), "0123456789");
  test::assert_eq(take.position(), u64{10});
}

SFC_TEST(take_zero_limit) {
  auto src = Str{"0123456789"}.as_bytes();
  auto take = Take{src, 0};

  u8 buf[4] = {};
  test::assert_eq(take.read(buf).ok(), Option{0UZ});
  test::assert_eq(take.position(), u64{0});
}

SFC_TEST(take_empty_buf) {
  auto src = Str{"0123456789"}.as_bytes();
  auto take = Take{src, 4};

  u8 buf[4] = {};
  test::assert_eq(take.read({buf, 0}).ok(), Option{0UZ});
  test::assert_eq(take.position(), u64{0});
}

SFC_TEST(take_set_limit) {
  auto src = Str{"0123456789"}.as_bytes();
  auto take = Take{src, 4};

  u8 buf[8] = {};
  test::assert_eq(take.read(buf).ok(), Option{4UZ});

  test::assert_eq(take.read(buf).ok(), Option{0UZ});

  // set_limit means "read n more bytes", and resets position
  take.set_limit(2);
  test::assert_eq(take.limit(), u64{2});
  test::assert_eq(take.position(), u64{0});
  test::assert_eq(take.read(buf).ok(), Option{2UZ});
  test::assert_eq(Str::from_utf8({buf, 2}), "45");
  test::assert_eq(take.position(), u64{2});

  take.set_limit(0);
  test::assert_eq(take.read(buf).ok(), Option{0UZ});
  test::assert_eq(take.position(), u64{0});
}

SFC_TEST(take_buf_reader) {
  u8 buf[256];

  auto src = Str{"0123456789"}.as_bytes();
  auto buf_read = BufReader::new_(src, buf);
  auto take = Take{buf_read, 5};

  auto out = List<u8>{};
  test::assert_eq(take.read_to_end(out).ok(), Option{5UZ});
  test::assert_eq(Str::from_utf8(out.as_slice()), "01234");
}

}  // namespace sfc::io
