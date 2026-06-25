//===--- Compilation.cpp - Veyra Compilation Graph -------------------------===//
//
// This file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implements the stable compilation object used by the Veyra driver to
// represent one deterministic compilation session, including kind/state
// classification helpers.
//
//===----------------------------------------------------------------------===//

#include "veyra/Driver/Compilation.h"

namespace veyra {
namespace driver {

//===----------------------------------------------------------------------===//
// Compilation kind
//===----------------------------------------------------------------------===//

const char *toString(CompilationKind kind) noexcept {
  switch (kind) {
  case CompilationKind::Invalid:
    return "Invalid";
  case CompilationKind::Full:
    return "Full";
  case CompilationKind::FrontendOnly:
    return "FrontendOnly";
  case CompilationKind::BackendOnly:
    return "BackendOnly";
  case CompilationKind::LinkOnly:
    return "LinkOnly";
  default:
    return "Unknown";
  }
}

//===----------------------------------------------------------------------===//
// Compilation state
//===----------------------------------------------------------------------===//

const char *toString(CompilationState state) noexcept {
  switch (state) {
  case CompilationState::Invalid:
    return "Invalid";
  case CompilationState::Created:
    return "Created";
  case CompilationState::Planned:
    return "Planned";
  case CompilationState::Running:
    return "Running";
  case CompilationState::Finished:
    return "Finished";
  case CompilationState::Failed:
    return "Failed";
  default:
    return "Unknown";
  }
}

} // namespace driver
} // namespace veyra