#include "sfc/log/logger.h"

namespace sfc::log {

namespace {

template <usize N>
struct SBuf {
  char _buf[N];
  usize _len = 0;

 public:
  auto as_str() const -> Str {
    return Str{_buf, _len};
  }

  void set_len(usize len) {
    _len = len;
  }

  void write_str(Str s) {
    const auto n = cmp::min(s._len, N - _len);
    ptr::copy_nonoverlapping(s._ptr, _buf + _len, n);
    _len += n;
  }
};

auto level_str(Level level) -> Str {
  switch (level) {
    case Level::Trace: return "[TRACE]";
    case Level::Debug: return "[DEBUG]";
    case Level::Info:  return "[INFO] ";
    case Level::Warn:  return "[WARN] ";
    case Level::Error: return "[ERROR]";
    case Level::Fatal: return "[FATAL]";
  }
  return "[INFO] ";
}

auto time_str(time::SystemTime time) -> Str {
  static thread_local auto sbuf = SBuf<32>{};
  static thread_local auto prev_sec = u64{0};

  const auto secs = time.as_secs();
  const auto millis = time.subsec_millis();

  // write seconds, only when the seconds changed
  if (secs != prev_sec) {
    prev_sec = secs;
    sbuf.set_len(0);

    const auto t = time::DateTime::from_local(time);
    fmt::write(sbuf,
               "{04}-{02}-{02} {02}:{02}:{02}.000",
               t.year,
               t.month,
               t.day,
               t.hour,
               t.minute,
               t.second);
  }

  if (millis != 0 && sbuf._len > 3) {
    // drop the ".000" suffix (3 chars), then append the real millis
    sbuf.set_len(sbuf._len - 3);
    fmt::write(sbuf, "{03}", millis);
  }

  return sbuf.as_str();
}

}  // namespace

auto Sink::push_str(Level level, Str message) -> void {
  const auto time_now = time::SystemTime::now();
  const auto time_str = log::time_str(time_now);
  const auto level_str = log::level_str(level);

  auto sbuf = SBuf<kMaxLen>{};
  fmt::write(sbuf, "{} {} {}\n", time_str, level_str, message);

  _vtbl.write_str(_self, sbuf.as_str());
}

void Sink::push_fmt(Level level, const fmt::Args& args) {
  const auto time_now = time::SystemTime::now();
  const auto time_str = log::time_str(time_now);
  const auto level_str = log::level_str(level);

  auto sbuf = SBuf<kMaxLen>{};
  fmt::write(sbuf, "{} {} {}\n", time_str, level_str, args);

  _vtbl.write_str(_self, sbuf.as_str());
}

void Sink::flush() {
  return _vtbl.flush(_self);
}

auto Logger::level() const -> Level {
  return _level;
}

void Logger::set_level(Level level) {
  _level = level;
}

void Logger::flush() {
  _sink.flush();
}

void Logger::write_str(Level level, Str message) {
  if (level < _level) {
    return;
  }

  _sink.push_str(level, message);
}

void Logger::write_fmt(Level level, const fmt::Args& args) {
  if (level < _level) {
    return;
  }

  _sink.push_fmt(level, args);
}

}  // namespace sfc::log
