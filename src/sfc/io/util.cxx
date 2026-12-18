#include "sfc/test/test.h"
#include "sfc/io/buf.h"
#include "sfc/io/util.h"

namespace sfc::io::test {

SFC_TEST(take_read) {
  auto src = Str{"0123456789"}.as_bytes();
  auto take = Take{src, 6};

  sfc::assert_eq(take.limit(), u64{6});
  sfc::assert_eq(take.position(), u64{0});

  u8 buf[4] = {};
  sfc::assert_eq(take.read(buf).ok(), Option{4UZ});
  sfc::assert_eq(Str::from_utf8(buf), "0123");
  sfc::assert_eq(take.position(), u64{4});

  sfc::assert_eq(take.read(buf).ok(), Option{2UZ});
  sfc::assert_eq(Str::from_utf8({buf, 2}), "45");
  sfc::assert_eq(take.position(), u64{6});

  sfc::assert_eq(take.read(buf).ok(), Option{0UZ});
  sfc::assert_eq(take.position(), u64{6});
}

SFC_TEST(take_read_exact) {
  auto src = Str{"0123456789"}.as_bytes();
  auto take = Take{src, 4};

  u8 buf[8] = {};
  sfc::assert_eq(take.read_exact({buf, 4}).err(), None{});
  sfc::assert_eq(Str::from_utf8({buf, 4}), "0123");

  sfc::assert_eq(take.read_exact(buf).err(), Option{io::Error::UnexpectedEof});
}

SFC_TEST(take_read_to_end) {
  auto src = Str{"0123456789"}.as_bytes();
  auto take = Take{src, 100};

  auto buf = List<u8>{};
  sfc::assert_eq(take.read_to_end(buf).ok(), Option{10UZ});
  sfc::assert_eq(Str::from_utf8(buf.as_slice()), "0123456789");
  sfc::assert_eq(take.position(), u64{10});
}

SFC_TEST(take_read_raw) {
  auto src = Str{"abcd"}.as_bytes();
  auto take = Take{src, 4};

  const auto val = take.read_raw<u32>().map([](u32 x) { return x == 0x64636261U; }).unwrap_or(false);
  sfc::assert_eq(val, true);
  sfc::assert_eq(take.position(), u64{4});

  auto short_take = Take{src, 3};
  sfc::assert_eq(short_take.read_raw<u32>().err(), Option{io::Error::UnexpectedEof});
}

SFC_TEST(take_zero_limit) {
  auto src = Str{"0123456789"}.as_bytes();
  auto take = Take{src, 0};

  u8 buf[4] = {};
  sfc::assert_eq(take.read(buf).ok(), Option{0UZ});
  sfc::assert_eq(take.position(), u64{0});
}

SFC_TEST(take_empty_buf) {
  auto src = Str{"0123456789"}.as_bytes();
  auto take = Take{src, 4};

  u8 buf[4] = {};
  sfc::assert_eq(take.read({buf, 0}).ok(), Option{0UZ});
  sfc::assert_eq(take.position(), u64{0});
}

SFC_TEST(take_set_limit) {
  auto src = Str{"0123456789"}.as_bytes();
  auto take = Take{src, 4};

  u8 buf[8] = {};
  sfc::assert_eq(take.read(buf).ok(), Option{4UZ});

  sfc::assert_eq(take.read(buf).ok(), Option{0UZ});

  // set_limit means "read n more bytes", and resets position
  take.set_limit(2);
  sfc::assert_eq(take.limit(), u64{2});
  sfc::assert_eq(take.position(), u64{0});
  sfc::assert_eq(take.read(buf).ok(), Option{2UZ});
  sfc::assert_eq(Str::from_utf8({buf, 2}), "45");
  sfc::assert_eq(take.position(), u64{2});

  take.set_limit(0);
  sfc::assert_eq(take.read(buf).ok(), Option{0UZ});
  sfc::assert_eq(take.position(), u64{0});
}

SFC_TEST(take_buf_reader) {
  u8 buf[256];

  auto src = Str{"0123456789"}.as_bytes();
  auto buf_read = BufReader::new_(src, buf);
  auto take = Take{buf_read, 5};

  auto out = List<u8>{};
  sfc::assert_eq(take.read_to_end(out).ok(), Option{5UZ});
  sfc::assert_eq(Str::from_utf8(out.as_slice()), "01234");
}

}  // namespace sfc::io::test
