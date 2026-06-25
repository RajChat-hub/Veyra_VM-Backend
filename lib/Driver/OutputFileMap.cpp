//===--- OutputFileMap.cpp - Veyra Output File Mapping ---------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation for stable output-mapping structures used by the driver to
// associate input files and compilation stages with concrete output paths in a
// deterministic, diagnostics-friendly form.
//
//===----------------------------------------------------------------------===//

#include "veyra/Driver/OutputFileMap.h"

namespace veyra {
namespace driver {

const char *toString(OutputKind kind) noexcept {
  switch (kind) {
  case OutputKind::Invalid:
    return "Invalid";
  case OutputKind::Tokens:
    return "Tokens";
  case OutputKind::AST:
    return "AST";
  case OutputKind::VIR:
    return "VIR";
  case OutputKind::LLVMIR:
    return "LLVMIR";
  case OutputKind::Assembly:
    return "Assembly";
  case OutputKind::Object:
    return "Object";
  case OutputKind::Executable:
    return "Executable";
  case OutputKind::Diagnostics:
    return "Diagnostics";
  case OutputKind::DependencyFile:
    return "DependencyFile";
  case OutputKind::Custom:
    return "Custom";
  default:
    return "Invalid";
  }
}

} // namespace driver
} // namespace veyra