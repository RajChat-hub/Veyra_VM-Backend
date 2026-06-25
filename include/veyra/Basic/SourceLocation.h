//===--- SourceLocation.h - Source Position and Range Support -------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public source position, source location, and source range declarations for
// the Veyra compiler toolchain. These types provide stable and lightweight
// tracking of file identity, byte offsets, line/column coordinates, and
// half-open source ranges across lexing, parsing, AST construction,
// diagnostics, semantic analysis, and VIR lowering.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_BASIC_SOURCELOCATION_H
#define VEYRA_BASIC_SOURCELOCATION_H

#include <cstdint>
#include <string>

namespace veyra {
namespace basic {

using FileID = std::uint32_t;

class SourcePosition final {
public:
  constexpr SourcePosition() noexcept
      : Offset_(0), Line_(0), Column_(0) {}

  constexpr SourcePosition(std::uint32_t offset,
                           std::uint32_t line,
                           std::uint32_t column) noexcept
      : Offset_(offset), Line_(line), Column_(column) {}

  [[nodiscard]] constexpr std::uint32_t getOffset() const noexcept {
    return Offset_;
  }

  [[nodiscard]] constexpr std::uint32_t getLine() const noexcept {
    return Line_;
  }

  [[nodiscard]] constexpr std::uint32_t getColumn() const noexcept {
    return Column_;
  }

  [[nodiscard]] constexpr bool isValid() const noexcept {
    return Line_ != 0 && Column_ != 0;
  }

  [[nodiscard]] constexpr bool isInvalid() const noexcept {
    return !isValid();
  }

  [[nodiscard]] constexpr bool operator==(const SourcePosition &other) const noexcept {
    return Offset_ == other.Offset_ &&
           Line_ == other.Line_ &&
           Column_ == other.Column_;
  }

  [[nodiscard]] constexpr bool operator!=(const SourcePosition &other) const noexcept {
    return !(*this == other);
  }

  [[nodiscard]] constexpr bool operator<(const SourcePosition &other) const noexcept {
    return Offset_ < other.Offset_;
  }

  [[nodiscard]] constexpr bool operator<=(const SourcePosition &other) const noexcept {
    return Offset_ <= other.Offset_;
  }

  [[nodiscard]] constexpr bool operator>(const SourcePosition &other) const noexcept {
    return Offset_ > other.Offset_;
  }

  [[nodiscard]] constexpr bool operator>=(const SourcePosition &other) const noexcept {
    return Offset_ >= other.Offset_;
  }

private:
  std::uint32_t Offset_;
  std::uint32_t Line_;
  std::uint32_t Column_;
};

class SourceLocation final {
public:
  constexpr SourceLocation() noexcept
      : File_(0), Position_() {}

  constexpr SourceLocation(FileID file, SourcePosition position) noexcept
      : File_(file), Position_(position) {}

  [[nodiscard]] constexpr FileID getFileID() const noexcept {
    return File_;
  }

  [[nodiscard]] constexpr const SourcePosition &getPosition() const noexcept {
    return Position_;
  }

  [[nodiscard]] constexpr std::uint32_t getOffset() const noexcept {
    return Position_.getOffset();
  }

  [[nodiscard]] constexpr std::uint32_t getLine() const noexcept {
    return Position_.getLine();
  }

  [[nodiscard]] constexpr std::uint32_t getColumn() const noexcept {
    return Position_.getColumn();
  }

  [[nodiscard]] constexpr bool isValid() const noexcept {
    return File_ != 0 && Position_.isValid();
  }

  [[nodiscard]] constexpr bool isInvalid() const noexcept {
    return !isValid();
  }

  [[nodiscard]] constexpr bool isFromFile(FileID file) const noexcept {
    return File_ == file;
  }

  [[nodiscard]] constexpr bool operator==(const SourceLocation &other) const noexcept {
    return File_ == other.File_ && Position_ == other.Position_;
  }

  [[nodiscard]] constexpr bool operator!=(const SourceLocation &other) const noexcept {
    return !(*this == other);
  }

private:
  FileID File_;
  SourcePosition Position_;
};

class SourceRange final {
public:
  constexpr SourceRange() noexcept
      : Begin_(), End_() {}

  constexpr SourceRange(SourceLocation begin, SourceLocation end) noexcept
      : Begin_(begin), End_(end) {}

  [[nodiscard]] constexpr const SourceLocation &getBegin() const noexcept {
    return Begin_;
  }

  [[nodiscard]] constexpr const SourceLocation &getEnd() const noexcept {
    return End_;
  }

  [[nodiscard]] constexpr bool isValid() const noexcept {
    return Begin_.isValid() &&
           End_.isValid() &&
           Begin_.getFileID() == End_.getFileID() &&
           Begin_.getOffset() <= End_.getOffset();
  }

  [[nodiscard]] constexpr bool isInvalid() const noexcept {
    return !isValid();
  }

  [[nodiscard]] constexpr bool isEmpty() const noexcept {
    return isValid() && Begin_.getOffset() == End_.getOffset();
  }

  [[nodiscard]] constexpr FileID getFileID() const noexcept {
    return Begin_.getFileID();
  }

  [[nodiscard]] bool contains(const SourceLocation &loc) const noexcept {
    if (!isValid() || !loc.isValid())
      return false;
    if (getFileID() != loc.getFileID())
      return false;
    return loc.getOffset() >= Begin_.getOffset() &&
           loc.getOffset() < End_.getOffset();
  }

  [[nodiscard]] bool containsInclusive(const SourceLocation &loc) const noexcept {
    if (!isValid() || !loc.isValid())
      return false;
    if (getFileID() != loc.getFileID())
      return false;
    return loc.getOffset() >= Begin_.getOffset() &&
           loc.getOffset() <= End_.getOffset();
  }

  [[nodiscard]] bool overlaps(const SourceRange &other) const noexcept;

  [[nodiscard]] static SourceRange fromBounds(SourceLocation begin,
                                              SourceLocation end) noexcept {
    return SourceRange(begin, end);
  }

private:
  SourceLocation Begin_;
  SourceLocation End_;
};

class PresumedLocation final {
public:
  PresumedLocation() = default;

  PresumedLocation(std::string filename,
                   std::uint32_t line,
                   std::uint32_t column)
      : Filename_(std::move(filename)), Line_(line), Column_(column) {}

  [[nodiscard]] const std::string &getFilename() const noexcept {
    return Filename_;
  }

  [[nodiscard]] std::uint32_t getLine() const noexcept {
    return Line_;
  }

  [[nodiscard]] std::uint32_t getColumn() const noexcept {
    return Column_;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return !Filename_.empty() && Line_ != 0 && Column_ != 0;
  }

private:
  std::string Filename_;
  std::uint32_t Line_ = 0;
  std::uint32_t Column_ = 0;
};

[[nodiscard]] std::string toString(const SourcePosition &pos);
[[nodiscard]] std::string toString(const SourceLocation &loc);
[[nodiscard]] std::string toString(const SourceRange &range);

[[nodiscard]] constexpr SourcePosition makeInvalidPosition() noexcept {
  return SourcePosition();
}

[[nodiscard]] constexpr SourceLocation makeInvalidLocation() noexcept {
  return SourceLocation();
}

[[nodiscard]] constexpr SourceRange makeInvalidRange() noexcept {
  return SourceRange();
}

} // namespace basic
} // namespace veyra

#endif // VEYRA_BASIC_SOURCELOCATION_H