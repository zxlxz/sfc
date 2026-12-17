# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

SFC is a zero-STL, Rust-inspired foundational library for modern C++23, focused on safety, determinism, and performance.

## Build and Test

```shell
cmake -B build                # configure
cmake --build build           # build
clang++ --std=c++23 ...       # c++23 compiler

./bin/sfc-test                                                # run all tests
./bin/sfc-test --gtest_list_tests                             # list tests (XML)
./bin/sfc-test --gtest_filter sfc::alloc::test.global_grow    # run one test
```

- A filter is `sfc::<mod>::test.<name>` or `sfc::<mod>::test.*`. Join several with `:` or `;`.
- A bare test name matches nothing, and the run still exits 0.
- No formatter or linter is wired into the build. `.clang-format` is the style source.

## Layout

- `src/sfc/<mod>/`: one directory per module. A unit is `<x>.h` + `<x>.cc`, with tests in `<x>.cxx`.
- `src/sfc/<mod>.h`: umbrella header. Users include `"sfc/<mod>.h"`.
- `src/sfc/sys/{posix,windows}/`: platform implementations.
- `cmake/`: shared CMake configs. `build/`: CMake output, don't edit.

Every `.cc` under `src/sfc/` is globbed into the `sfc` library and every `.cxx` into `sfc-test`, so new files and modules need no CMake edits.

## Architecture

dirs:
- `src`: source files
- `bin`: compiled binaries
- `lib`: compiled libraries
- `tmp`: temporary files, USER and AGENT can use freely
- `cmake/`: CMake configs
- `build/`: CMake output, don't edit

## Design

- Support Clang/GCC and require C++23.
- API design is similar to Rust std library.

## Unit tests

- Tests go in `<x>.cxx`, inside `namespace sfc::<mod>::test`. The namespace is the suite, so it sets the filter name.
- Assertions: `assert_eq`, `assert_ne`, `assert_lt`, `assert_le`, `assert_gt`, `assert_ge`, `assert_flt_eq`, `assert_flt_ne`.

- Test example:

```cpp
#include "sfc/test/test.h"

namespace sfc::io::test {   // replace `io` with your module
  SFC_TEST(buf_read) {
    sfc::assert_eq(a, b);
    sfc::assert_ne(a, b);
  }
}
```

## Conventions

- No C++ standard headers, no `std::`.
- Errors are `Result<T, E>` / `Option<T>`. `panic` unwinds by throwing, so exceptions must stay enabled.
