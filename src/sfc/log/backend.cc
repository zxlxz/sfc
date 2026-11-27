#include "sfc/log/backend.h"
#include "sfc/log/logger.h"
#include "sfc/io/stdio.h"

namespace sfc::log {

void ConsoleBackend::write_str(Str str) {
  io::Stdout().write_str(str);
}

void ConsoleBackend::flush() {}

FileBackend::FileBackend(fs::File file) : _file{mem::move(file)} {}

FileBackend::~FileBackend() = default;

void FileBackend::write_str(Str s) {
  (void)_file.write_str(s);
}

void FileBackend::flush() {
  (void)_file.flush();
}

void GlobalBackend::set_file(fs::File file) noexcept {
  _file = mem::move(file);
}

void GlobalBackend::write_str(Str s) {
  if (!_file) {
    io::Stdout().write_str(s);
    return;
  }

  (void)_file->write_str(s);
}

void GlobalBackend::flush() {
  if (_file) {
    (void)_file->flush();
  }
}

auto global() -> Logger& {
  static auto backend = GlobalBackend{};
  static auto logger = Logger{backend};
  return logger;
}

}  // namespace sfc::log
