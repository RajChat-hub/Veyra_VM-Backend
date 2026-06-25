//===--- FileSystem.h - Compiler File and Path Utilities ------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public filesystem and path utility declarations for the Veyra compiler
// toolchain. This subsystem provides lightweight, compiler-oriented support
// for file loading, file writing, path querying, path normalization, and
// simple path manipulation used by source management, driver execution,
// diagnostics, and build pipeline components.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_BASIC_FILESYSTEM_H
#define VEYRA_BASIC_FILESYSTEM_H

#include "veyra/Basic/Error.h"
#include "veyra/Basic/Memory.h"
#include "veyra/Basic/StringRef.h"

#include <string>

namespace veyra {
namespace basic {

enum class FileKind : unsigned char {
  None = 0,
  RegularFile,
  Directory,
  Other
};

class FileStatus final {
public:
  FileStatus() = default;
  FileStatus(bool exists, FileKind kind, std::uint64_t size) noexcept
      : Exists_(exists), Kind_(kind), Size_(size) {}

  [[nodiscard]] bool exists() const noexcept {
    return Exists_;
  }

  [[nodiscard]] bool isRegularFile() const noexcept {
    return Exists_ && Kind_ == FileKind::RegularFile;
  }

  [[nodiscard]] bool isDirectory() const noexcept {
    return Exists_ && Kind_ == FileKind::Directory;
  }

  [[nodiscard]] FileKind kind() const noexcept {
    return Kind_;
  }

  [[nodiscard]] std::uint64_t size() const noexcept {
    return Size_;
  }

private:
  bool Exists_ = false;
  FileKind Kind_ = FileKind::None;
  std::uint64_t Size_ = 0;
};

class FileSystem final {
public:
  [[nodiscard]] static bool exists(StringRef path);
  [[nodiscard]] static bool isRegularFile(StringRef path);
  [[nodiscard]] static bool isDirectory(StringRef path);

  [[nodiscard]] static ErrorOr<FileStatus> status(StringRef path);

  [[nodiscard]] static ErrorOr<ByteBuffer> readFile(StringRef path);
  [[nodiscard]] static Error writeFile(StringRef path, const ByteBuffer &buffer);
  [[nodiscard]] static Error writeFile(StringRef path, StringRef text);

  [[nodiscard]] static ErrorOr<std::string> currentWorkingDirectory();

  [[nodiscard]] static std::string joinPath(StringRef lhs, StringRef rhs);
  [[nodiscard]] static std::string normalizePath(StringRef path);
  [[nodiscard]] static std::string parentPath(StringRef path);
  [[nodiscard]] static std::string filename(StringRef path);
  [[nodiscard]] static std::string stem(StringRef path);
  [[nodiscard]] static std::string extension(StringRef path);

  [[nodiscard]] static bool isAbsolutePath(StringRef path);
  [[nodiscard]] static char preferredSeparator() noexcept;

private:
  [[nodiscard]] static std::string normalizeSeparators(StringRef path);
};

} // namespace basic
} // namespace veyra

#endif // VEYRA_BASIC_FILESYSTEM_H