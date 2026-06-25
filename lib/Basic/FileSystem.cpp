//===--- FileSystem.cpp - Compiler File and Path Utilities ----------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation of filesystem and path utility support for the Veyra compiler
// toolchain. This file provides lightweight, compiler-oriented helpers for
// file existence checks, source file loading, output file writing, working
// directory lookup, and simple path transformations used by the source
// manager, driver, diagnostics, and frontend pipeline.
//
//===----------------------------------------------------------------------===//

#include "veyra/Basic/FileSystem.h"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <system_error>
#include <vector>

namespace veyra {
namespace basic {

namespace fs = std::filesystem;

static Error makePathError(ErrorCode code, StringRef path, const char *message) {
  std::ostringstream out;
  out << message;
  if (!path.empty()) {
    out << ": " << path.str();
  }
  return Error::failure(code, getCategoryForErrorCode(code), out.str());
}

bool FileSystem::exists(StringRef path) {
  if (path.empty()) {
    return false;
  }

  std::error_code ec;
  return fs::exists(fs::u8path(path.str()), ec) && !ec;
}

bool FileSystem::isRegularFile(StringRef path) {
  if (path.empty()) {
    return false;
  }

  std::error_code ec;
  return fs::is_regular_file(fs::u8path(path.str()), ec) && !ec;
}

bool FileSystem::isDirectory(StringRef path) {
  if (path.empty()) {
    return false;
  }

  std::error_code ec;
  return fs::is_directory(fs::u8path(path.str()), ec) && !ec;
}

ErrorOr<FileStatus> FileSystem::status(StringRef path) {
  if (path.empty()) {
    return makePathError(ErrorCode::InvalidArgument, path,
                         "filesystem status requires a non-empty path");
  }

  std::error_code ec;
  const fs::path p = fs::u8path(path.str());

  const bool pathExists = fs::exists(p, ec);
  if (ec) {
    return makePathError(ErrorCode::FileNotFound, path,
                         "failed to query filesystem status");
  }

  if (!pathExists) {
    return FileStatus(false, FileKind::None, 0);
  }

  FileKind kind = FileKind::Other;
  if (fs::is_regular_file(p, ec)) {
    kind = FileKind::RegularFile;
  } else if (fs::is_directory(p, ec)) {
    kind = FileKind::Directory;
  }

  std::uint64_t size = 0;
  if (kind == FileKind::RegularFile) {
    std::error_code sizeEc;
    size = static_cast<std::uint64_t>(fs::file_size(p, sizeEc));
    if (sizeEc) {
      size = 0;
    }
  }

  return FileStatus(true, kind, size);
}

ErrorOr<ByteBuffer> FileSystem::readFile(StringRef path) {
  if (path.empty()) {
    return makePathError(ErrorCode::InvalidArgument, path,
                         "readFile requires a non-empty path");
  }

  std::ifstream input(path.str(), std::ios::binary);
  if (!input) {
    return makePathError(ErrorCode::FileReadFailed, path,
                         "failed to open file for reading");
  }

  input.seekg(0, std::ios::end);
  const std::streamoff endPos = input.tellg();
  if (endPos < 0) {
    return makePathError(ErrorCode::FileReadFailed, path,
                         "failed to determine file size");
  }

  input.seekg(0, std::ios::beg);

  ByteBuffer buffer(static_cast<std::size_t>(endPos));
  if (endPos > 0) {
    input.read(reinterpret_cast<char *>(buffer.data()),
               static_cast<std::streamsize>(endPos));
    if (!input) {
      return makePathError(ErrorCode::FileReadFailed, path,
                           "failed to read entire file");
    }
  }

  return buffer;
}

Error FileSystem::writeFile(StringRef path, const ByteBuffer &buffer) {
  if (path.empty()) {
    return makePathError(ErrorCode::InvalidArgument, path,
                         "writeFile requires a non-empty path");
  }

  std::ofstream output(path.str(), std::ios::binary | std::ios::trunc);
  if (!output) {
    return makePathError(ErrorCode::FileWriteFailed, path,
                         "failed to open file for writing");
  }

  if (!buffer.empty()) {
    output.write(reinterpret_cast<const char *>(buffer.data()),
                 static_cast<std::streamsize>(buffer.size()));
    if (!output) {
      return makePathError(ErrorCode::FileWriteFailed, path,
                           "failed to write file contents");
    }
  }

  return Error::success();
}

Error FileSystem::writeFile(StringRef path, StringRef text) {
  if (path.empty()) {
    return makePathError(ErrorCode::InvalidArgument, path,
                         "writeFile requires a non-empty path");
  }

  std::ofstream output(path.str(), std::ios::binary | std::ios::trunc);
  if (!output) {
    return makePathError(ErrorCode::FileWriteFailed, path,
                         "failed to open file for writing");
  }

  if (!text.empty()) {
    output.write(text.data(), static_cast<std::streamsize>(text.size()));
    if (!output) {
      return makePathError(ErrorCode::FileWriteFailed, path,
                           "failed to write text contents");
    }
  }

  return Error::success();
}

ErrorOr<std::string> FileSystem::currentWorkingDirectory() {
  std::error_code ec;
  const fs::path cwd = fs::current_path(ec);
  if (ec) {
    return Error::failure(ErrorCode::RuntimeFailure,
                          ErrorCategory::Runtime,
                          "failed to query current working directory");
  }

  return cwd.u8string();
}

std::string FileSystem::normalizeSeparators(StringRef path) {
  std::string result = path.str();
  for (char &ch : result) {
    if (ch == '\\' || ch == '/') {
      ch = preferredSeparator();
    }
  }
  return result;
}

std::string FileSystem::joinPath(StringRef lhs, StringRef rhs) {
  if (lhs.empty()) {
    return normalizePath(rhs);
  }
  if (rhs.empty()) {
    return normalizePath(lhs);
  }

  fs::path joined = fs::u8path(lhs.str()) / fs::u8path(rhs.str());
  return joined.u8string();
}

std::string FileSystem::normalizePath(StringRef path) {
  if (path.empty()) {
    return std::string();
  }

  std::error_code ec;
  fs::path p = fs::u8path(path.str());
  p = p.lexically_normal();
  (void)ec;
  return normalizeSeparators(p.u8string());
}

std::string FileSystem::parentPath(StringRef path) {
  if (path.empty()) {
    return std::string();
  }

  fs::path p = fs::u8path(path.str());
  return normalizeSeparators(p.parent_path().u8string());
}

std::string FileSystem::filename(StringRef path) {
  if (path.empty()) {
    return std::string();
  }

  fs::path p = fs::u8path(path.str());
  return p.filename().u8string();
}

std::string FileSystem::stem(StringRef path) {
  if (path.empty()) {
    return std::string();
  }

  fs::path p = fs::u8path(path.str());
  return p.stem().u8string();
}

std::string FileSystem::extension(StringRef path) {
  if (path.empty()) {
    return std::string();
  }

  fs::path p = fs::u8path(path.str());
  return p.extension().u8string();
}

bool FileSystem::isAbsolutePath(StringRef path) {
  if (path.empty()) {
    return false;
  }

  std::error_code ec;
  const bool result = fs::path(fs::u8path(path.str())).is_absolute();
  (void)ec;
  return result;
}

char FileSystem::preferredSeparator() noexcept {
#if defined(_WIN32)
  return '\\';
#else
  return '/';
#endif
}

} // namespace basic
} // namespace veyra