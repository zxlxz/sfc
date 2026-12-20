#include "sfc/test.h"

namespace sfc::ptr {

struct LifeCnt {
  int* _cnt;

 public:
  LifeCnt(int& cnt) : _cnt{&cnt} {
    *_cnt += 1;
  }

  ~LifeCnt() {
    *_cnt -= 1;
  }

  LifeCnt(const LifeCnt& other) noexcept : _cnt{other._cnt} {
    *_cnt += 1;
  }
};

struct RefCnt {
  int* _cnt;

 public:
  RefCnt(int& cnt) : _cnt{&cnt} {
    *_cnt += 1;
  }

  ~RefCnt() {
    if (_cnt != nullptr) {
      *_cnt -= 1;
    }
  }

  RefCnt(RefCnt&& other) noexcept : _cnt{other._cnt} {
    other._cnt = nullptr;
  }
};

SFC_TEST(unique) {
  using UPtr = ptr::Unique<int>;

  auto p1 = UPtr{};
  test::assert_eq(p1.ptr(), nullptr);

  auto val = 3;
  auto u2 = UPtr{&val};
  auto& u2_ptr = u2._ptr;
  test::assert_eq(u2.ptr(), &val);
  test::assert_eq(u2.ptr(), &val);

  auto u3 = mem::move(u2);
  test::assert_eq(u3.ptr(), &val);
  test::assert_eq(u2_ptr, nullptr);
}

SFC_TEST(read_write_ref) {
  int cnt = 0;

  alignas(RefCnt) char buf[sizeof(RefCnt)];
  auto dst = ptr::cast<RefCnt>(buf);

  {
    ptr::write(dst, RefCnt{cnt});
    test::assert_eq(cnt, 1);
  }

  {
    auto tmp = ptr::read(dst);
    test::assert_eq(cnt, 1);
  }

  test::assert_eq(cnt, 0);
}

SFC_TEST(read_write_life) {
  int cnt = 0;

  alignas(LifeCnt) char buf[sizeof(LifeCnt)];
  auto dst = ptr::cast<LifeCnt>(buf);

  {
    ptr::write(dst, LifeCnt{cnt});
    test::assert_eq(cnt, 1);
  }

  {
    auto tmp = ptr::read(dst);
    test::assert_eq(cnt, 1);
  }

  test::assert_eq(cnt, 0);
}

SFC_TEST(drop_in_place) {
  int cnt = 0;

  alignas(RefCnt) char buf[sizeof(RefCnt)];
  auto* p = new (buf) RefCnt{cnt};
  test::assert_eq(cnt, 1);

  // drop (p, 0)
  ptr::drop_in_place(p, 0);
  test::assert_eq(cnt, 1);

  // drop(p, 1)
  ptr::drop_in_place(p);
  test::assert_eq(cnt, 0);
}

SFC_TEST(write_bytes) {
  union {
    u32 v2u;
    u8 v8b[4];
  };

  ptr::write_bytes(&v2u, 0x01, 1);
  test::assert_eq(v8b[0], 0x01);
  test::assert_eq(v8b[1], 0x01);
  test::assert_eq(v8b[2], 0x01);
  test::assert_eq(v8b[3], 0x01);
}

SFC_TEST(copy) {
  int v[] = {1, 1, 2, 2};
  ptr::copy(v, v + 2, 2);
  test::assert_eq(v[0], 1);
  test::assert_eq(v[1], 1);
  test::assert_eq(v[2], 1);
  test::assert_eq(v[3], 1);
}

SFC_TEST(copy_nonoverlapping) {
  int v[] = {1, 1, 2, 2};
  ptr::copy_nonoverlapping(v, v + 2, 2);
  test::assert_eq(v[0], 1);
  test::assert_eq(v[1], 1);
  test::assert_eq(v[2], 1);
  test::assert_eq(v[3], 1);
}

SFC_TEST(shift_elements_left) {
  int v[] = {0, 1, 2, 3, 4};
  ptr::shift_elements_left(v + 1, 4, 1);
  test::assert_eq(v[0], 1);
  test::assert_eq(v[1], 2);
  test::assert_eq(v[2], 3);
  test::assert_eq(v[3], 4);
  test::assert_eq(v[4], 4);
}

SFC_TEST(shift_elements_right) {
  int v[] = {0, 1, 2, 3, 4};
  ptr::shift_elements_right(v, 4, 1);
  test::assert_eq(v[0], 0);
  test::assert_eq(v[1], 0);
  test::assert_eq(v[2], 1);
  test::assert_eq(v[3], 2);
  test::assert_eq(v[4], 3);
}

}  // namespace sfc::ptr
