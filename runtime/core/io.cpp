//===--- io.cpp - Veyra Runtime I/O Utilities ------------------------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Internal runtime I/O helpers for Veyra.
// No public header — used by runtime + CRT + generated code helpers.
//
// Features:
//  - stdout/stderr printing
//  - file read/write helpers
//  - line input
//  - simple buffered writer
//  - minimal dependency, portable C++
//
//===----------------------------------------------------------------------===//

#include "veyra_runtime/alloc.h"

#include <cstdio>
#include <cstring>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra_runtime {
namespace io {

//===----------------------------------------------------------------------===//
// Basic stdout / stderr
//===----------------------------------------------------------------------===//

void print(const char *text) {
  if (!text) return;
  std::fputs(text, stdout);
}

void println(const char *text) {
  if (text) std::fputs(text, stdout);
  std::fputc('\n', stdout);
}

void eprint(const char *text) {
  if (!text) return;
  std::fputs(text, stderr);
}

void eprintln(const char *text) {
  if (text) std::fputs(text, stderr);
  std::fputc('\n', stderr);
}

void flush_stdout() {
  std::fflush(stdout);
}

void flush_stderr() {
  std::fflush(stderr);
}

//===----------------------------------------------------------------------===//
// File utilities
//===----------------------------------------------------------------------===//

[[nodiscard]] bool file_exists(const char *path) {
  if (!path) return false;
  FILE *f = std::fopen(path, "rb");
  if (!f) return false;
  std::fclose(f);
  return true;
}

[[nodiscard]] std::uint64_t file_size(const char *path) {
  if (!path) return 0;

  FILE *f = std::fopen(path, "rb");
  if (!f) return 0;

  std::fseek(f, 0, SEEK_END);
  long size = std::ftell(f);
  std::fclose(f);

  return size < 0 ? 0 : static_cast<std::uint64_t>(size);
}

[[nodiscard]] char *read_file(const char *path, std::uint64_t *out_size) {
  if (!path) return nullptr;

  FILE *f = std::fopen(path, "rb");
  if (!f) return nullptr;

  std::fseek(f, 0, SEEK_END);
  long size = std::ftell(f);
  std::rewind(f);

  if (size <= 0) {
    std::fclose(f);
    return nullptr;
  }

  char *buffer = static_cast<char *>(
      veyra_alloc(nullptr, static_cast<std::size_t>(size + 1), alignof(char)));

  if (!buffer) {
    std::fclose(f);
    return nullptr;
  }

  std::size_t read = std::fread(buffer, 1, size, f);
  std::fclose(f);

  buffer[read] = '\0';

  if (out_size) {
    *out_size = read;
  }

  return buffer;
}

[[nodiscard]] bool write_file(const char *path,
                             const void *data,
                             std::uint64_t size) {
  if (!path || !data) return false;

  FILE *f = std::fopen(path, "wb");
  if (!f) return false;

  std::size_t written = std::fwrite(data, 1, size, f);
  std::fclose(f);

  return written == size;
}

//===----------------------------------------------------------------------===//
// Line input
//===----------------------------------------------------------------------===//

[[nodiscard]] char *read_line() {
  constexpr std::size_t chunk = 256;

  std::vector<char> buffer;
  buffer.reserve(chunk);

  int c = 0;
  while ((c = std::getc(stdin)) != EOF) {
    if (c == '\n') break;
    buffer.push_back(static_cast<char>(c));
  }

  if (buffer.empty() && c == EOF) {
    return nullptr;
  }

  char *out = static_cast<char *>(
      veyra_alloc(nullptr, buffer.size() + 1, alignof(char)));

  if (!out) return nullptr;

  std::memcpy(out, buffer.data(), buffer.size());
  out[buffer.size()] = '\0';

  return out;
}

//===----------------------------------------------------------------------===//
// Buffered writer
//===----------------------------------------------------------------------===//

class BufferedWriter {
public:
  explicit BufferedWriter(FILE *file, std::size_t capacity = 4096)
      : File_(file), Capacity_(capacity) {
    Buffer_.reserve(capacity);
  }

  ~BufferedWriter() {
    flush();
  }

  bool write(const char *text) {
    if (!text) return true;
    return write_bytes(text, std::strlen(text));
  }

  bool write_bytes(const void *data, std::size_t size) {
    if (!data) return false;

    const char *ptr = static_cast<const char *>(data);

    for (std::size_t i = 0; i < size; ++i) {
      Buffer_.push_back(ptr[i]);
      if (Buffer_.size() >= Capacity_) {
        if (!flush()) return false;
      }
    }
    return true;
  }

  bool write_char(char c) {
    Buffer_.push_back(c);
    if (Buffer_.size() >= Capacity_) {
      return flush();
    }
    return true;
  }

  bool flush() {
    if (Buffer_.empty()) return true;

    std::size_t written =
        std::fwrite(Buffer_.data(), 1, Buffer_.size(), File_);

    if (written != Buffer_.size()) {
      return false;
    }

    Buffer_.clear();
    return true;
  }

private:
  FILE *File_ = nullptr;
  std::size_t Capacity_ = 0;
  std::vector<char> Buffer_;
};

//===----------------------------------------------------------------------===//
// Convenience helpers
//===----------------------------------------------------------------------===//

void print_int(std::int64_t value) {
  std::printf("%lld", static_cast<long long>(value));
}

void println_int(std::int64_t value) {
  print_int(value);
  std::fputc('\n', stdout);
}

void print_float(double value) {
  std::printf("%f", value);
}

void println_float(double value) {
  print_float(value);
  std::fputc('\n', stdout);
}

} // namespace io
} // namespace veyra_runtime
