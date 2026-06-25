//===--- SourceManager.cpp - Source File and Buffer Management ------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation of source file and buffer management for the Veyra compiler
// toolchain. This file provides source file loading, virtual buffer support,
// line-start indexing, file identifier tracking, and offset-to-location
// mapping used by the lexer, parser, diagnostics, semantic analysis, and
// later VIR/source debug support.
//
//===----------------------------------------------------------------------===//

#include "veyra/Basic/SourceManager.h"

#include <algorithm>
#include <utility>

namespace veyra {
namespace basic {

std::vector<std::uint32_t> SourceManager::buildLineOffsets(StringRef text) {
  std::vector<std::uint32_t> offsets;
  offsets.push_back(0);

  for (std::uint32_t i = 0; i < static_cast<std::uint32_t>(text.size()); ++i) {
    if (text[i] == '\n') {
      offsets.push_back(i + 1);
    }
  }

  return offsets;
}

const SourceFile *SourceManager::findFile(FileID id) const noexcept {
  if (id == 0)
    return nullptr;

  for (const auto &file : Files_) {
    if (file.ID == id)
      return &file;
  }

  return nullptr;
}

SourceFile *SourceManager::findFile(FileID id) noexcept {
  if (id == 0)
    return nullptr;

  for (auto &file : Files_) {
    if (file.ID == id)
      return &file;
  }

  return nullptr;
}

ErrorOr<FileID> SourceManager::addSourceFile(StringRef path) {
  if (path.empty()) {
    return Error::failure(
        ErrorCode::InvalidArgument,
        ErrorCategory::General,
        "addSourceFile requires a non-empty path");
  }

  auto fileResult = FileSystem::readFile(path);
  if (!fileResult) {
    return fileResult.getError();
  }

  const ByteBuffer &buffer = fileResult.getValue();
  std::string text;
  if (!buffer.empty()) {
    text.assign(reinterpret_cast<const char *>(buffer.data()), buffer.size());
  }

  SourceFile file;
  file.ID = NextFileID_++;
  file.Path = FileSystem::normalizePath(path);
  file.Buffer = std::move(text);
  file.LineOffsets = buildLineOffsets(StringRef(file.Buffer));

  Files_.push_back(std::move(file));
  return Files_.back().ID;
}

ErrorOr<FileID> SourceManager::addSourceBuffer(StringRef virtualPath, StringRef text) {
  if (virtualPath.empty()) {
    return Error::failure(
        ErrorCode::InvalidArgument,
        ErrorCategory::General,
        "addSourceBuffer requires a non-empty virtual path");
  }

  SourceFile file;
  file.ID = NextFileID_++;
  file.Path = FileSystem::normalizePath(virtualPath);
  file.Buffer = text.str();
  file.LineOffsets = buildLineOffsets(StringRef(file.Buffer));

  Files_.push_back(std::move(file));
  return Files_.back().ID;
}

bool SourceManager::hasFile(FileID id) const noexcept {
  return findFile(id) != nullptr;
}

std::size_t SourceManager::getFileCount() const noexcept {
  return Files_.size();
}

const SourceFile *SourceManager::getFile(FileID id) const noexcept {
  return findFile(id);
}

SourceFile *SourceManager::getFile(FileID id) noexcept {
  return findFile(id);
}

StringRef SourceManager::getBuffer(FileID id) const noexcept {
  const SourceFile *file = findFile(id);
  if (file == nullptr)
    return StringRef();
  return file->text();
}

const std::string &SourceManager::getPath(FileID id) const noexcept {
  static const std::string kEmpty;
  const SourceFile *file = findFile(id);
  return file ? file->Path : kEmpty;
}

ErrorOr<SourcePosition> SourceManager::getPosition(FileID id,
                                                   std::uint32_t offset) const {
  const SourceFile *file = findFile(id);
  if (file == nullptr) {
    return Error::failure(
        ErrorCode::InvalidSourceLocation,
        ErrorCategory::Source,
        "unknown source file id");
  }

  if (offset > file->Buffer.size()) {
    return Error::failure(
        ErrorCode::InvalidSourceLocation,
        ErrorCategory::Source,
        "source offset is outside the file buffer");
  }

  const auto &lineOffsets = file->LineOffsets;
  auto it = std::upper_bound(lineOffsets.begin(), lineOffsets.end(), offset);

  std::uint32_t lineIndex = 0;
  if (it == lineOffsets.begin()) {
    lineIndex = 0;
  } else {
    lineIndex = static_cast<std::uint32_t>((it - lineOffsets.begin()) - 1);
  }

  const std::uint32_t lineStart = lineOffsets[lineIndex];
  const std::uint32_t line = lineIndex + 1;
  const std::uint32_t column = (offset - lineStart) + 1;

  return SourcePosition(offset, line, column);
}

ErrorOr<SourceLocation> SourceManager::getLocation(FileID id,
                                                   std::uint32_t offset) const {
  auto pos = getPosition(id, offset);
  if (!pos) {
    return pos.getError();
  }

  return SourceLocation(id, pos.getValue());
}

ErrorOr<SourceRange> SourceManager::getRange(FileID id,
                                             std::uint32_t beginOffset,
                                             std::uint32_t endOffset) const {
  if (endOffset < beginOffset) {
    return Error::failure(
        ErrorCode::InvalidSourceLocation,
        ErrorCategory::Source,
        "source range end offset cannot be less than begin offset");
  }

  auto beginLoc = getLocation(id, beginOffset);
  if (!beginLoc) {
    return beginLoc.getError();
  }

  auto endLoc = getLocation(id, endOffset);
  if (!endLoc) {
    return endLoc.getError();
  }

  return SourceRange(beginLoc.getValue(), endLoc.getValue());
}

PresumedLocation SourceManager::getPresumedLocation(SourceLocation loc) const {
  if (!loc.isValid()) {
    return PresumedLocation();
  }

  const SourceFile *file = findFile(loc.getFileID());
  if (file == nullptr) {
    return PresumedLocation();
  }

  return PresumedLocation(file->Path, loc.getLine(), loc.getColumn());
}

std::uint32_t SourceManager::getLineCount(FileID id) const noexcept {
  const SourceFile *file = findFile(id);
  if (file == nullptr)
    return 0;
  return static_cast<std::uint32_t>(file->LineOffsets.size());
}

std::uint32_t SourceManager::getBufferSize(FileID id) const noexcept {
  const SourceFile *file = findFile(id);
  if (file == nullptr)
    return 0;
  return static_cast<std::uint32_t>(file->Buffer.size());
}

} // namespace basic
} // namespace veyra