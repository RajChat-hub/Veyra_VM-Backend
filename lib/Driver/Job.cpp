//===--- Job.cpp - Veyra Compilation Job Descriptions ----------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation of stable compilation-job structures used by the driver to
// represent frontend, backend, assembler, linker, and utility execution nodes
// in a deterministic, diagnostics-friendly form.
//
//===----------------------------------------------------------------------===//

#include "veyra/Driver/Job.h"

namespace veyra {
namespace driver {

const char *toString(JobKind kind) noexcept {
  switch (kind) {
  case JobKind::Invalid:
    return "Invalid";
  case JobKind::Frontend:
    return "Frontend";
  case JobKind::Backend:
    return "Backend";
  case JobKind::Assemble:
    return "Assemble";
  case JobKind::Link:
    return "Link";
  case JobKind::Interpret:
    return "Interpret";
  case JobKind::Copy:
    return "Copy";
  case JobKind::Remove:
    return "Remove";
  case JobKind::Custom:
    return "Custom";
  default:
    return "Invalid";
  }
}

const char *toString(JobState state) noexcept {
  switch (state) {
  case JobState::Invalid:
    return "Invalid";
  case JobState::Created:
    return "Created";
  case JobState::Queued:
    return "Queued";
  case JobState::Running:
    return "Running";
  case JobState::Finished:
    return "Finished";
  case JobState::Failed:
    return "Failed";
  case JobState::Skipped:
    return "Skipped";
  default:
    return "Invalid";
  }
}

const char *toString(JobActionKind kind) noexcept {
  switch (kind) {
  case JobActionKind::Invalid:
    return "Invalid";
  case JobActionKind::Parse:
    return "Parse";
  case JobActionKind::Sema:
    return "Sema";
  case JobActionKind::EmitVIR:
    return "EmitVIR";
  case JobActionKind::EmitLLVM:
    return "EmitLLVM";
  case JobActionKind::EmitAssembly:
    return "EmitAssembly";
  case JobActionKind::EmitObject:
    return "EmitObject";
  case JobActionKind::EmitExecutable:
    return "EmitExecutable";
  case JobActionKind::Assemble:
    return "Assemble";
  case JobActionKind::Link:
    return "Link";
  case JobActionKind::Interpret:
    return "Interpret";
  case JobActionKind::Custom:
    return "Custom";
  default:
    return "Invalid";
  }
}

} // namespace driver
} // namespace veyra