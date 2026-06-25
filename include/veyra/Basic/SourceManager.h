//===--- SourceManager.h - Source File and Buffer Management --------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public source file and buffer management declarations for the Veyra
// compiler toolchain. This subsystem owns source file registration, source
// buffers, line-start indexing, file identifiers, and offset-to-location
// mapping used by lexing, parsing, diagnostics, semantic analysis, and VIR
// debug mapping.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_BASIC_SOURCEMANAGER_H
#define VEYRA_BASIC_SOURCEMANAGER_H

#include "veyra/Basic/Error.h"
#include "veyra/Basic/FileSystem.h"
#include "veyra/Basic/SourceLocation.h"
#include "veyra/Basic/StringRef.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace basic {

struct SourceFile final {
  FileID ID = 0;
  std::string Path;
  std::string Buffer;
  std::vector<std::uint32_t> LineOffsets;

  [[nodiscard]] bool valid() const noexcept {
    return ID != 0 && !Path.empty();
  }

  [[nodiscard]] bool empty() const noexcept {
    return Buffer.empty();
  }

  [[nodiscard]] std::size_t size() const noexcept {
    return Buffer.size();
  }

  [[nodiscard]] StringRef text() const noexcept {
    return StringRef(Buffer);
  }
};

class SourceManager final {
public:
  SourceManager() = default;

  [[nodiscard]] ErrorOr<FileID> addSourceFile(StringRef path);
  [[nodiscard]] ErrorOr<FileID> addSourceBuffer(StringRef virtualPath, StringRef text);

  [[nodiscard]] bool hasFile(FileID id) const noexcept;
  [[nodiscard]] std::size_t getFileCount() const noexcept;

  [[nodiscard]] const SourceFile *getFile(FileID id) const noexcept;
  [[nodiscard]] SourceFile *getFile(FileID id) noexcept;

  [[nodiscard]] StringRef getBuffer(FileID id) const noexcept;
  [[nodiscard]] const std::string &getPath(FileID id) const noexcept;

  [[nodiscard]] ErrorOr<SourceLocation> getLocation(FileID id,
                                                    std::uint32_t offset) const;

  [[nodiscard]] ErrorOr<SourcePosition> getPosition(FileID id,
                                                    std::uint32_t offset) const;

  [[nodiscard]] ErrorOr<SourceRange> getRange(FileID id,
                                              std::uint32_t beginOffset,
                                              std::uint32_t endOffset) const;

  [[nodiscard]] PresumedLocation getPresumedLocation(SourceLocation loc) const;

  [[nodiscard]] std::uint32_t getLineCount(FileID id) const noexcept;
  [[nodiscard]] std::uint32_t getBufferSize(FileID id) const noexcept;

private:
  [[nodiscard]] static std::vector<std::uint32_t>
  buildLineOffsets(StringRef text);

  [[nodiscard]] const SourceFile *findFile(FileID id) const noexcept;
  [[nodiscard]] SourceFile *findFile(FileID id) noexcept;

private:
  FileID NextFileID_ = 1;
  std::vector<SourceFile> Files_;
};

} // namespace basic
} // namespace veyra

#endif // VEYRA_BASIC_SOURCEMANAGER_H