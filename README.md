# SFC (Standard Foundation for C++)

[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](https://www.gnu.org/licenses/gpl-3.0)
[![Language: C++23](https://img.shields.io/badge/Language-C%2B%2B23-purple.svg)](https://isocpp.org/)
[![Platforms](https://img.shields.io/badge/Platforms-Windows%20%7C%20macOS%20%7C%20Linux-orange.svg)](https://isocpp.org/)
[![No STL](https://img.shields.io/badge/Dependency-0%20%F0%9F%9A%AB%20STL-brightgreen.svg)](#)
[![PRs Welcome](https://img.shields.io/badge/PRs-Welcome-blue.svg)](#contributing)

> A zero-STL, Rust-inspired foundational library for modern C++23 applications focused on safety, determinism, and performance – built from scratch so you control every byte.

---

## Why SFC?

The C++ standard library is large, legacy-constrained, ABI-fragile, and sometimes unpredictable across platforms. Embedded, systems, tooling, game, and low-latency domains often need:

* Deterministic behavior (no surprise allocations / hidden slow paths)
* Tight binary size and no dependency on libstdc++ / MSVCPRT
* Unified, expressive, ergonomic APIs (Rust-like `Result`, `Option`, ownership types)
* Cross-platform primitives without #ifdef sprawl

SFC re-imagines the “stdlib” surface for C++23 with explicit design: minimal unsafe surface, predictable memory, and composable primitives.

---

## ✨ Feature Highlights

| Domain | What You Get | Notes |
|--------|--------------|-------|
| Core types | `Option<T>`, `Result<T, E>`, `Tuple`, `Variant`, `Slice<T>`, `Str` | Error handling and composition first |
| Ownership | `Box<T>`, `Arc<T>`, `RawBuf<T>` | Deterministic lifetimes, no STL smart pointers |
| Memory | Pluggable allocators, `Layout`, `mem::swap` / `move` / `take` | Allocation is always explicit |
| Collections | `List<T>`, `String`, `Queue<T>`, `StrSet`, `StrMap<V>` | Purpose-built, STL-free |
| Concurrency | `Mutex`, `Condvar`, `Atomic`, `RingBuf`, MPMC channel, threads | Portable and lean |
| I/O & FS | `io::Result`, `Read` / `Write` / `Seek`, files, buffered I/O, `Path` | One error model on Windows and POSIX |
| Time | `Duration`, `Instant`, `SystemTime`, `DateTime` | Monotonic and wall clocks |
| Logging | Level-filtered logger with console and file backends | Plain functions, no macros |
| Ser/De | JSON serializer and deserializer | Opt in with two member functions |
| CLI | `Clap` command-line parser | Flags, options and positional arguments |
| FFI & env | `CString`, `Library`, environment variables | Thin, safe wrappers over the C API |

---

## 🔍 Design Principles

1. Zero STL dependency – everything is internally defined. Only C and OS headers are used.
2. Fail fast: use `panic::panic_fmt` for broken invariants and `Result` / `Option` for expected failures.
3. No hidden allocations: APIs surface ownership and lifetime.
4. Cross-platform parity: the same signatures on Windows, macOS and Linux. Platform code lives only in `sys/`.
5. Small and auditable: each module stays focused.
6. Borrow before own: `Slice<T>` and `Str` are non-owning views.

---

## 🏁 Getting Started

### Requirements

* A C++23 compiler: Clang or GCC.
* CMake 4.0 or newer.

### Build and test

```bash
cmake -B build
cmake --build build

# run all tests
./bin/sfc-test
```

The build produces the static library `lib/libsfc.a` and the test runner `bin/sfc-test`.

### Use it in your project

```bash
git submodule add https://github.com/<yourfork>/sfc external/sfc
```

```cmake
add_subdirectory(external/sfc)

target_link_libraries(your_app PRIVATE sfc)
target_include_directories(your_app PRIVATE external/sfc/src)
```

### Minimal example

```cpp
#include "sfc/alloc.h"
#include "sfc/io.h"

using namespace sfc;

int main() {
  int raw[] = {1, 2, 3};
  auto xs = List<int>::from(raw);
  io::println("numbers = {:?}", xs);
  return 0;
}
```

---

## A Tour of SFC

Every snippet below is part of a program that builds and runs against the current library. They assume `using namespace sfc;` and the umbrella headers of the modules they use, for example `"sfc/fs.h"` or `"sfc/sync.h"`.

### Option and Result

`Option<T>` is a value that may be absent. `Result<T, E>` is a value or an error. I/O functions return `io::Result<T>`, whose error is the `io::Error` enum.

```cpp
auto nick_of(Str user) -> Option<Str> {
  if (user == "ada") return Str{"countess"};
  return {};
}

auto file_size(Str path) -> io::Result<usize> {
  auto bytes = _TRY(fs::read(path));  // returns the Err early, yields the Ok value
  return bytes.len();
}

void demo() {
  auto a = nick_of("ada").unwrap_or("unknown");
  auto b = nick_of("bob").map([](Str s) { return s.len(); });

  io::println("{} {}", a, mem::move(b).unwrap_or(0));  // countess 0
  io::println("{}", file_size("README.md"));           // Ok(<size in bytes>)
  io::println("{}", file_size("missing.txt"));         // Err(io::Error::NotFound)
}
```

`_TRY(expr)` plays the role of Rust's `?`.

### Strings, slices and lists

`Str` and `Slice<T>` borrow memory. `String` and `List<T>` own it.

```cpp
int raw[] = {3, 1, 2};
auto xs = List<int>::from(raw);
xs.push(4);

auto sum = xs.iter().fold(0, [](int acc, const int& v) { return acc + v; });

auto s = String::from("Hello");
s.push_str(", world");

auto kv = Str{"key=value"}.split_once('=').unwrap();

auto scores = collections::StrMap<int>::new_();
scores.insert("alice", 90);
auto alice = scores.get("alice");

io::println("{} {} {} -> {} alice:{}", sum, xs, kv._0, kv._1, alice.unwrap());
// 10 [3, 1, 2, 4] key -> value alice:90
```

### Formatting

Format strings are checked at compile time. `{}` prints a type in its display form and `{:?}` in its debug form. The parser also handles fill, alignment, width, precision, sign and type fields.

```cpp
io::print("{} ", x);     // no newline
io::println("{}", x);    // stdout, with newline
io::eprintln("{}", x);   // stderr
auto s = string::format("{}: {}", name, value);
```

### Your own types

A type becomes printable by defining `fmt`. It becomes JSON-serializable by defining `serialize`. An iterator inherits `iter::Iterator<Item>` and defines `next`.

```cpp
struct Point {
  int x = 0;
  int y = 0;

  // trait: fmt::Display
  void fmt(fmt::Formatter& f) const {
    f.debug_struct("Point").field("x", x).field("y", y).finish();
  }

  // trait: serde::Serialize
  void serialize(auto&& ser) const {
    auto obj = ser.serialize_obj();
    obj.serialize_entry("x", x).serialize_entry("y", y).finish();
  }
};

struct Countdown : iter::Iterator<int> {
  int _n = 0;

  auto next() noexcept -> Option<int> {
    if (_n <= 0) return {};
    return _n--;
  }
};

void demo() {
  io::println("{}", Point{3, 4});                          // Point{x: 3, y: 4}
  io::println("{}", serde::json::to_string(Point{3, 4}));  // {"x": 3, "y": 4}
  io::println("{}", Countdown{._n = 5}.fold(0, [](int a, int v) { return a + v; }));  // 15
}
```

### Ownership, threads and time

`Box<T>` owns one value. `Arc<T>` shares one with atomic reference counting. A `Mutex` holds no data itself: `lock()` returns a guard, and you protect the data you choose.

`JoinHandle::join()` returns `Ok(true)` when the worker returns normally and `Ok(false)` when it throws. It returns `Err(NotJoinable)` when the handle is empty (for example, after a successful join), or `Err(OsError)` when a native operation fails.

```cpp
void demo() {
  auto b = Box<int>::new_(7);
  auto shared = sync::Arc<String>::new_(String::from("shared"));
  io::println("{} {}", *b, shared->len());  // 7 6

  auto counter = sync::Mutex{};
  auto value = 0;
  {
    auto scope = thread::Scope{};
    scope.spawn([&]() {
      auto lock = counter.lock();
      value += 1;
    });
  }  // the scope joins its threads here

  auto start = time::Instant::now();
  thread::sleep(time::Duration::from_millis(5));
  io::println("value = {}, slept {} us", value, start.elapsed().as_micros());
}
```

### Files

`fs::File` opens, reads, writes and seeks. Free functions cover the common cases.

```cpp
auto f = fs::File::open("data.bin");                       // io::Result<fs::File>
auto bytes = fs::read("data.bin");                         // io::Result<List<u8>>
auto w = fs::write("out.bin", Str{"payload"}.as_bytes());  // io::Result<>
auto meta = fs::metadata("data.bin");                      // io::Result<fs::Metadata>
auto dir = fs::read_dir(".");                              // io::Result<fs::ReadDir>
```

### Logging

```cpp
log::global().set_level(log::Level::Info);
log::info("user {} logged in", name);
log::error("disk full");
```

Log lines look like `2026-12-18 03:10:25.953 [INFO]  user ada logged in`.

### Command-line arguments

```cpp
const Str args[] = {"--verbose", "-o=out.txt"};
auto cli = app::Clap{"demo"};
cli.flag("verbose", "Enable verbose output");
cli.opt("o:output", "Output file", "FILE");
cli.parse(args);

auto flag = cli.get_flag("verbose");
auto out = cli.get("output");
io::println("{} {}", mem::move(out).unwrap_or("a.out"), mem::move(flag).unwrap_or(false));
// out.txt true
```

---

## Notes for Rust and std Users

These are the places where SFC differs from what you might expect:

* **Namespaces.** Core and alloc names are available in `sfc` (`sfc::Option`, `sfc::List`, `sfc::String`). Everything else keeps its module prefix: `collections::Queue`, `sync::Mutex`, `fs::Path`, `app::Clap`, `time::Instant`.
* **Combinators consume.** `map`, `and_then`, `unwrap_or` and friends on an owned `Option` or `Result` take the object by rvalue reference. On a named variable, write `mem::move(x).unwrap_or(v)`.
* **No `operator<<`.** Use `io::println` or `string::format`.
* **Indexing panics.** `xs[i]` asserts that `i` is in range. A fallible access returns an `Option`, for example `xs.first()` or `map.get(key)`.
* **Allocation failure panics.** Allocating functions do not return `Result`.
* **`StrSet` and `StrMap` are not hash tables.** Keys are stored inline in 16-byte blocks and looked up by a linear scan, which makes them compact and fast for small tables.
* **Iterators borrow.** `xs.iter()` points into `xs`. Keep the container alive, and do not call `.iter()` on a temporary.
* **Exceptions stay enabled.** SFC does not use exceptions in its API, but a panic unwinds by throwing, and the test runner catches it.

---

## 🔬 Testing

Tests live next to sources (`*.cxx`) and run through the single `sfc-test` runner. A test is declared with `SFC_TEST(name)` and registers itself by static initialization.

```cpp
#include "sfc/test/test.h"

namespace sfc::list::test {  // namespace of the tested type + `::test`
  SFC_TEST(push) {
    auto xs = List<int>::new_();
    xs.push(1);
    sfc::assert_eq(xs.len(), 1U);
  }
}
```

The namespace is the test suite, so it also names the filter:

```bash
# list all tests
./bin/sfc-test --gtest_list_tests

# run the tests of one unit
./bin/sfc-test --gtest_filter 'sfc::list::test.*'

# run a single test
./bin/sfc-test --gtest_filter='sfc::alloc::test.global_grow'
```

A filter must start with the full namespace of the unit. A bare test name matches nothing, and the run still exits 0. Test expectations use `sfc::assert_eq`, `assert_ne`, `assert_lt`, `assert_le`, `assert_gt`, `assert_ge` and, for floating point, `assert_flt_eq`.

---

## 🧩 Module Map

```
core/         Option, Result, Tuple, Variant, Slice, Str, Range, iterators,
              formatting, numeric helpers, io::Error, Duration, panic
alloc/        allocators (System, FixedBuf, Arena), RawBuf, Box, String, List
collections/  Queue, StrSet, StrMap
sync/         Arc, Mutex, ReentrantLock, Condvar, Atomic, RingBuf, mpmc Channel
thread/       spawn, Scope, Builder, JoinHandle
io/           io::Result, Read / Write / Seek, File, stdout / stderr, buffered I/O
fs/           Path, File, Metadata, directory access
time/         Instant, SystemTime, DateTime
log/          logger, console and file backends
serde/        JSON serializer and deserializer
env/          environment variables
ffi/          CString, Library
app/          Clap
sys/          platform layer: posix/ and windows/ implementations
```

Each module lives in `src/sfc/<mod>/`. A unit is `<x>.h` + `<x>.cc`, with its tests in `<x>.cxx`. Users include the umbrella header `"sfc/<mod>.h"`.

---

## ⚖️ Comparison Snapshot

| Concern | std:: | SFC |
|---------|-------|-----|
| Error handling | Return codes / exceptions | `Result<T,E>` + panicking asserts |
| Optional values | `std::optional` | `Option<T>` with combinators |
| Strings | `std::string` | Borrowed `Str` and owning `String` |
| Collections | Broad, legacy semantics | Purpose-built, STL-free, predictable |
| ABI / linkage | Vendor and version sensitive | Self-contained static library |
| Formatting | `<format>` heavy machinery | Lightweight `Fmts<N>` with compile-time placeholder count checking |
| Hidden allocations | Possible in algorithms | Surfaced and explicit |

---

## 🗺️ Roadmap (Indicative)

* [ ] Arena / bump allocator polish
* [ ] Async executor + IO integration
* [ ] More zero-copy serde backends
* [ ] Tracing + structured logging sink
* [ ] Additional lock-free data structures

Star or watch the repo to follow progress. PRs welcome (see below).

---

## 🤝 Contributing

We optimize for small, reviewable changes.

1. Fork & branch (`feat/xyz` or `fix/abc`).
2. Write tests next to the code (`something.cxx`) using `SFC_TEST` + `sfc::assert_*`.
3. Keep STL out – only C library and OS headers. C++ facilities come from `sfc/core`.
4. Use existing patterns for memory and error handling: `Result` / `Option`, `panic::panic_fmt` in failure branches, no direct `throw`.
5. Run `sfc-test` and ensure a clean `-Wall -Wextra` build.
6. Open a PR with a concise rationale, and benchmark notes if it is perf-related.

Please avoid large refactors without prior discussion (issue first).

---

## ❓ FAQ

**Q: Why LGPL-3.0 ?**
Alignment with strong copyleft for foundational correctness; future dual-licensing may be discussed.

**Q: Can I use this in production today?**
Early stage; APIs may evolve. Lock a commit if shipping.

**Q: Does it replace the entire standard library?**
No. It offers a curated core; you can mix parts, but the goal is self-sufficiency.

**Q: Exceptions?**
The API never throws and never uses `std::exception`. Internally a panic unwinds by throwing a private error type, so build with exceptions enabled.

**Q: Allocator strategy?**
Allocators are small structs with `allocate`, `deallocate`, `grow` and `shrink`. `List`, `Queue` and `RawBuf` take one as their last template parameter; it defaults to `alloc::Global`.

---

## 🔐 Safety Notes

Where raw pointers or unsafe casts are required, they’re isolated and documented. The public surface favors value semantics + explicit ownership.

---

## 🌐 Platform Support

| Platform | Compiler | Notes |
|----------|----------|-------|
| Windows | ClangCL | Unified APIs |
| Linux | Clang / GCC | glibc and musl intended |
| macOS | Clang | Unified APIs |

---

## 📦 Integration Tips

* Build static: no global runtime surprises.
* Keep exceptions enabled.
* LTO is enabled automatically for `Release` and `RelWithDebInfo` builds.

---

## 📜 License

Distributed under LGPL-3.0 – see [LICENSE](LICENSE). For commercial or alternative licensing discussions, open an issue.

---

## ⭐ Support & Momentum

If this vision resonates:

* Star to signal interest
* Watch for roadmap evolution
* Open issues for pain points / gaps
* Contribute focused PRs

Your feedback now directly shapes the direction before APIs harden.

---

## Acknowledgements

Inspired by ideas proven in the Rust standard library ecosystem and other modern systems frameworks, reinterpreted for idiomatic C++23 without legacy ballast.

---

Happy hacking — unleash modern patterns without dragging all of libstd along.

— The SFC Project
