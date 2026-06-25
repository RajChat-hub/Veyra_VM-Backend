//===--- SourceLocation.cpp - Source Position and Range Support -----------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation of source position, source location, and source range support
// for the Veyra compiler toolchain. These utilities provide stable formatting,
// containment checks, and overlap logic used by lexing, parsing, AST nodes,
// diagnostics, semantic analysis, and VIR lowering.
//
//===----------------------------------------------------------------------===//

#include "veyra/Basic/SourceLocation.h"

#include <sstream>
#include <utility>

namespace veyra {
namespace basic {

bool SourceRange::overlaps(const SourceRange &other) const noexcept {
  if (!isValid() || !other.isValid())
    return false;

  if (getFileID() != other.getFileID())
    return false;

  const std::uint32_t thisBegin = Begin_.getOffset();
  const std::uint32_t thisEnd   = End_.getOffset();
  const std::uint32_t otherBegin = other.getBegin().getOffset();
  const std::uint32_t otherEnd   = other.getEnd().getOffset();

  return thisBegin < otherEnd && otherBegin < thisEnd;
}

std::string toString(const SourcePosition &pos) {
  std::ostringstream out;

  if (!pos.isValid()) {
    out << "<invalid-position>";
    return out.str();
  }

  out << pos.getLine() << ':' << pos.getColumn()
      << " [offset=" << pos.getOffset() << ']';
  return out.str();
}

std::string toString(const SourceLocation &loc) {
  std::ostringstream out;

  if (!loc.isValid()) {
    out << "<invalid-location>";
    return out.str();
  }

  out << "file#" << loc.getFileID()
      << ':' << loc.getLine()
      << ':' << loc.getColumn()
      << " [offset=" << loc.getOffset() << ']';
  return out.str();
}

std::string toString(const SourceRange &range) {
  std::ostringstream out;

  if (!range.isValid()) {
    out << "<invalid-range>";
    return out.str();
  }

  out << "file#" << range.getFileID()
      << ":(" << range.getBegin().getLine()
      << ',' << range.getBegin().getColumn()
      << ")-(" << range.getEnd().getLine()
      << ',' << range.getEnd().getColumn()
      << ")"
      << " [offsets=" << range.getBegin().getOffset()
      << ".." << range.getEnd().getOffset() << ']';

  return out.str();
}

} // namespace basic
} // namespace veyra