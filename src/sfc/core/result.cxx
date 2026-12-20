#include "sfc/test.h"
#include "sfc/core/result.h"

namespace sfc::result {

enum E {
  E0,
  EA,
  EB,
};

auto to_str(E val) -> Str {
  switch (val) {
    case E0: return "E0";
    case EA: return "EA";
    case EB: return "EB";
    default: return "Unknown";
  }
}

SFC_TEST(simple) {
  using Res = result::Result<int, E>;

  const auto ok = Res{1};
  test::assert_eq(ok.is_ok(), true);
  test::assert_eq(ok.is_err(), false);

  const auto err = Res{EA};
  test::assert_eq(err.is_ok(), false);
  test::assert_eq(err.is_err(), true);
}

SFC_TEST(move) {
  using Res = result::Result<String, E>;

  auto x = Res{String::from("hello")};
  test::assert_eq(x.as_ok(), Option{"hello"});

  auto y = mem::move(x);
  test::assert_eq(y.as_ok(), Option{"hello"});
}

SFC_TEST(to_option) {
  using Res = result::Result<int, E>;

  test::assert_eq(Res{1}.ok(), Option{1});
  test::assert_eq(Res{1}.err(), Option<E>{});

  test::assert_eq(Res{EA}.ok(), Option<int>{});
  test::assert_eq(Res{EA}.err(), Option{EA});
}

SFC_TEST(unwrap) {
  using Res = result::Result<int, E>;

  test::assert_eq(Res{1}.unwrap(), 1);
  test::assert_eq(Res{1}.unwrap_or(2), 1);

  test::assert_eq(Res{EA}.unwrap_or(2), 2);
  test::assert_eq(Res{EA}.unwrap_err(), EA);
}

SFC_TEST(and) {
  using Res = result::Result<int, E>;

  test::assert_eq((Res{1} & Res{2}), Res{2});
  test::assert_eq((Res{EA} & Res{2}), Res{EA});
}

SFC_TEST(or) {
  using Res = result::Result<int, E>;
  test::assert_eq((Res{1} | Res{2}), Res{1});
  test::assert_eq((Res{EA} | Res{2}), Res{2});
}

SFC_TEST(and_then) {
  using Res = result::Result<int, E>;

  auto add1 = [](auto x) { return Res{x + 1}; };

  test::assert_eq(Res{10}.and_then(add1), Res{11});
  test::assert_eq(Res{EA}.and_then(add1), Res{EA});
}

SFC_TEST(or_else) {
  using Res = result::Result<int, E>;
  auto ret1 = [] { return Res{1}; };

  test::assert_eq(Res{10}.or_else(ret1), Res{10});
  test::assert_eq(Res{EA}.or_else(ret1), Res{1});
}

SFC_TEST(map) {
  using Res = result::Result<int, E>;
  auto add1 = [](auto x) { return x + 1; };

  test::assert_eq(Res{10}.map(add1), Res{11});
  test::assert_eq(Res{EA}.map(add1), Res{EA});
}

SFC_TEST(map_err) {
  using Res = result::Result<int, E>;
  auto toEB = [](auto) { return EB; };

  test::assert_eq(Res{10}.map_err(toEB), Res{10});
  test::assert_eq(Res{EA}.map_err(toEB), Res{EB});
}

SFC_TEST(ref) {
  using Res = result::Result<int&, E>;

  int x = 10;

  {
    auto ok = Res{x};
    test::assert_eq(ok.as_ok(), Option{10});
    test::assert_eq(ok.as_ok(), Option{10});
    test::assert_eq(ok.as_err(), Option<E>{});
  }

  {
    auto err = Res{EA};
    test::assert_eq(err.as_ok(), Option<int>{});
    test::assert_eq(err.as_err(), Option{EA});
  }
}

}  // namespace sfc::result
