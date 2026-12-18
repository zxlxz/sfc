# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

SFC is a zero-STL, Rust-inspired foundational library for modern C++23, focused on safety, determinism, and performance.

## Build and Test

Build and test only the `sys` code selected for the host OS. The local development environment provides only the host toolchain and SDK. For example, on macOS, validate only the macOS path in `sys/posix` and skip the Linux and Windows paths.

```shell
# configure
cmake -B build

# build
cmake --build build

# codegen check for a single file
clang++ --std=c++23 -Isrc -O2 -S tmp/<x>.cc -o tmp/<x>.s

# run all tests
./bin/sfc-test

# list tests (XML)
./bin/sfc-test --gtest_list_tests

# run one test
./bin/sfc-test --gtest_filter sfc::alloc::test.global_grow
```

- A filter is `sfc::<...>::test.<name>` or `sfc::<...>::test.*`, where `<...>` is the namespace of the tested type.
- A filter only covers the units it names. `sfc::alloc::test.*` runs `alloc.cxx` only, not `boxed`, `list` or `string`.
- Join several filters with `:` or `;`.
- A bare test name matches nothing, and the run still exits 0.
- No formatter or linter is wired into the build. `.clang-format` is the style source.

## Layout

- `src/sfc/<mod>/`: one directory per module. It contains the module implementation.
  - `<x>.h` + `<x>.cc`: a unit. `<x>.cxx`: the tests of this unit.
  - `src/sfc/<mod>.h`: the umbrella header of the module. Users include `"sfc/<mod>.h"`. Exceptions:
    - `serde` has no umbrella header. Include `"sfc/serde/json.h"`.
    - `env` has no `.h` in its directory. Its API is declared in `src/sfc/env.h`.
- `src/sfc/sys/`: the platform layer.
  - `sys/<x>.h`: picks `sys/posix/<x>.h` or `sys/windows/<x>.h` by `#if`.
  - `sys/{posix, windows}/<x>.h` + `<x>.cc`: the implementation. OS headers are included only in these `.cc` files.
- `cmake/`: CMake scripts.
- `bin`: compiled binaries.
- `lib`: compiled libraries.
- `build/`: Build output, don't edit.
- `tmp`: scratch sources and compiler output. USER and AGENT can use it freely. It is git-ignored and not part of the build.

Every `.cc` and `.cxx` under `src/sfc/` is globbed into the build, so new files need no CMake edits. A new module needs one line: `sfc_add_mod(<mod>)` in `src/sfc/CMakeLists.txt`.

## Namespaces

- A type lives in `sfc::<unit>::`, named after its unit: `sfc::option::Option`, `sfc::list::List`, `sfc::boxed::Box`. There is no `sfc::core` namespace.
- Some units add one level: `sfc::collections::queue::Queue`, `sfc::sync::mpmc::Channel`, `sfc::sync::ringbuf::RingBuf`.
- Only core and alloc types are re-exported into `sfc` with `using` (`sfc::Option`, `sfc::Result`, `sfc::String`, `sfc::List`). Others must be qualified: `collections::Queue`, `sync::Mutex`, `fs::Path`.
- Helpers stay qualified even in core: `mem::move`, `mem::swap`, `num::max_value`, `iter::Iterator`.
- `sfc::io` is shared by two places: `core/io.h` defines `io::Error` and `io::Result<T>` (`T` defaults to `Unit`), and the `io/` module builds on them.

## Design

- Support Clang/GCC and require C++23.
- API design is similar to Rust std library.
- Portable code has no platform `#if`. It calls `sys::...` functions, which have the same signature on every platform.
- A type that allocates is built by a static factory: `new_()`, `with_capacity(n)`, `from_...()`. Its default constructor is the empty state.
- Panics go through `sfc::assert_(cond, fmt, ...)` or `panic::panic_fmt`. Never write `throw` directly.
- `_TRY(expr)` is the `?` operator of Rust: it returns the `Err` early and yields the `Ok` value.
- Operators stand in for Rust traits and are tagged with a `// trait: Name` comment: `operator*` derefs to a `Slice` or `Str`, `operator[]` indexes or sub-slices. There is no `operator<<`.
- A type is printable once it defines `void fmt(auto& f) const`. An enum needs a free `to_str(E)`.
- An iterator inherits `iter::Iterator<Item>` and defines `auto next() noexcept -> Option<Item>`. The adapters (`map`, `filter`, `for_each`, ...) consume the iterator by value.
- An allocator provides `allocate`, `allocate_zeroed`, `deallocate`, `grow` and `shrink`. It is the last template parameter of a container and defaults to `alloc::Global`.

## Unit tests

- Tests go in `<x>.cxx`, inside the namespace of the tested type plus `::test`. This namespace is the suite, so it sets the filter name.
- Assertions: `assert_eq`, `assert_ne`, `assert_lt`, `assert_le`, `assert_gt`, `assert_ge`, `assert_flt_eq`, `assert_flt_ne`.

- Test example:

```cpp
#include "sfc/test/test.h"

namespace sfc::list::test {   // namespace of the type + `::test`
  SFC_TEST(push) {
    sfc::assert_eq(a, b);
    sfc::assert_ne(a, b);
  }
}
```

## Conventions

- No C++ standard headers, no `std::`.
- Move assignment uses `mem::swap` to swap the contents of `*this` and `other`, instead of calling the destructor directly, to keep it `noexcept`.
- Errors are `Result<T, E>` / `Option<T>`. `panic` unwinds by throwing, so exceptions must stay enabled.
- Private members are named `_name` and declared first.
