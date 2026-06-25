//===--- DriverOptions.cpp - Veyra Driver Option Structures ----------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public driver-option implementation for the Veyra compiler toolchain.
//
//===----------------------------------------------------------------------===//

#include "veyra/Driver/DriverOptions.h"

namespace veyra {
namespace driver {

//===----------------------------------------------------------------------===//
// DriverActionKind
//===----------------------------------------------------------------------===//

const char *toString(DriverActionKind kind) noexcept {
  switch (kind) {
  case DriverActionKind::Invalid:
    return "Invalid";
  case DriverActionKind::Parse:
    return "Parse";
  case DriverActionKind::Sema:
    return "Sema";
  case DriverActionKind::EmitVIR:
    return "EmitVIR";
  case DriverActionKind::EmitLLVM:
    return "EmitLLVM";
  case DriverActionKind::EmitAssembly:
    return "EmitAssembly";
  case DriverActionKind::EmitObject:
    return "EmitObject";
  case DriverActionKind::EmitExecutable:
    return "EmitExecutable";
  case DriverActionKind::DumpAST:
    return "DumpAST";
  case DriverActionKind::DumpTokens:
    return "DumpTokens";
  case DriverActionKind::Interpret:
    return "Interpret";
  case DriverActionKind::PrintVersion:
    return "PrintVersion";
  case DriverActionKind::PrintHelp:
    return "PrintHelp";
  default:
    return "Invalid";
  }
}

//===----------------------------------------------------------------------===//
// DriverInputKind
//===----------------------------------------------------------------------===//

const char *toString(DriverInputKind kind) noexcept {
  switch (kind) {
  case DriverInputKind::Invalid:
    return "Invalid";
  case DriverInputKind::Source:
    return "Source";
  case DriverInputKind::VIR:
    return "VIR";
  case DriverInputKind::LLVMIR:
    return "LLVMIR";
  case DriverInputKind::Object:
    return "Object";
  case DriverInputKind::Assembly:
    return "Assembly";
  default:
    return "Invalid";
  }
}

//===----------------------------------------------------------------------===//
// DriverOutputKind
//===----------------------------------------------------------------------===//

const char *toString(DriverOutputKind kind) noexcept {
  switch (kind) {
  case DriverOutputKind::Invalid:
    return "Invalid";
  case DriverOutputKind::None:
    return "None";
  case DriverOutputKind::Tokens:
    return "Tokens";
  case DriverOutputKind::AST:
    return "AST";
  case DriverOutputKind::VIR:
    return "VIR";
  case DriverOutputKind::LLVMIR:
    return "LLVMIR";
  case DriverOutputKind::Assembly:
    return "Assembly";
  case DriverOutputKind::Object:
    return "Object";
  case DriverOutputKind::Executable:
    return "Executable";
  default:
    return "Invalid";
  }
}

} // namespace driver
} // namespace veyra