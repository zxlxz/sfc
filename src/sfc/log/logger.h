#pragma once

#include "sfc/time.h"
#include "sfc/alloc.h"

namespace sfc::log {

enum class Level { Trace, Debug, Info, Warn, Error, Fatal };

class Sink {
  static constexpr usize kMaxLen = 1024;

  struct VTbl {
    void (*write_str)(void*, Str);
    void (*flush)(void*);
  };

  template <class X>
  static constexpr auto sVTBL = VTbl{
      .write_str = [](void* x, Str s) { return ((X*)x)->write_str(s); },
      .flush = [](void* x) { return ((X*)x)->flush(); },
  };

  void* _self;
  const VTbl& _vtbl;

 public:
  template <trait::not_<Sink> X>
  explicit Sink(X& x) : _self{&x}, _vtbl{sVTBL<X>} {}

 public:
  void push_str(Level level, Str message);
  void push_fmt(Level level, fmt::Args args);
  void flush();
};

class Logger {
  Sink _sink;
  Level _level{Level::Info};

 public:
  explicit Logger(auto& sink) noexcept : _sink{sink} {}

 public:
  auto level() const -> Level;
  void set_level(Level level);

  void flush();
  void write_str(Level level, Str message);
  void write_fmt(Level level, fmt::Args args);
};

auto global() -> Logger&;

template <class... U>
void trace(const fmt::Fmts<sizeof...(U)>& fmts, const U&... args) {
  log::global().write_fmt(Level::Trace, fmt::Args{fmts, args...});
}

template <class... U>
void debug(const fmt::Fmts<sizeof...(U)>& fmts, const U&... args) {
  log::global().write_fmt(Level::Debug, fmt::Args{fmts, args...});
}

template <class... U>
void info(const fmt::Fmts<sizeof...(U)>& fmts, const U&... args) {
  log::global().write_fmt(Level::Info, fmt::Args{fmts, args...});
}

template <class... U>
void warn(const fmt::Fmts<sizeof...(U)>& fmts, const U&... args) {
  log::global().write_fmt(Level::Warn, fmt::Args{fmts, args...});
}

template <class... U>
void error(const fmt::Fmts<sizeof...(U)>& fmts, const U&... args) {
  log::global().write_fmt(Level::Error, fmt::Args{fmts, args...});
}

template <class... U>
void fatal(const fmt::Fmts<sizeof...(U)>& fmts, const U&... args) {
  log::global().write_fmt(Level::Fatal, fmt::Args{fmts, args...});
}

}  // namespace sfc::log
