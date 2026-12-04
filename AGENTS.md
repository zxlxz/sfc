# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

SFC is a zero-STL, Rust-inspired foundational library for modern C++23, focused on safety, determinism, and performance.

## Build and Test

```shell
cmake -B build                # configure
cmake --build build           # build

./build/bin/sfc-test                                                # all tests
./build/bin/sfc-test --gtest_list_tests                             # list tests (XML)
./build/bin/sfc-test --gtest_filter 'sfc::alloc::test.*'            # one module
./build/bin/sfc-test --gtest_filter 'sfc::alloc::test.global_grow'  # one test

clang --std=c++23 -O2 -Isrc <source.cc> -S -o <target.s>                # codegen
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

Layers, each depending only on those above it:

1. core types:
  - `u8`, `u16`, `u32`, `u64`, `usize`
  - `i8`, `i16`, `i32`, `i64`, `isize`
  - `f32`, `f64`
  - `Option<T>`
  - `Result<T, E>`
  - `Tuple<T...>`
  - `Variant<T...>`
  - `Slice<T>`, `Str`
2. alloc types:
  - `Box<T>` (as Rust's `Box<T>`)
  - `String` (as Rust's `String`)
  - `List<T>` (as Rust's `Vec<T>`)
3. collections:
  - `Queue`
  - `StrSet` (as Rust's `HashSet<Str>`)
  - `StrMap` (as Rust's `HashMap<Str, V>`)

## Conventions

- No C++ standard headers, no `std::`.
- Types live in `sfc::<mod>::` and are re-exported into `sfc` with `using`.
- Errors are `Result<T, E>` / `Option<T>`. `panic` unwinds by throwing, so exceptions must stay enabled.

## Design

- Only Support Clang (no GCC or MSVC) and require C++23
- Compare with Rust's standard library for similar patterns and idioms.
- Don't read Rust source or try to build Rust code. Focus on the design patterns and idioms.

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

## Notes

- Move assignment use `mem::swap` to swap the contents of `*this` and `other`, instead of calling the destructor directly, to keep it `noexcept`.
