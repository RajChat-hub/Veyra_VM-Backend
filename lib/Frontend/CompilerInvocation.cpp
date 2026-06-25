//===--- CompilerInvocation.cpp - Veyra Frontend Compiler Invocation -------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation of the stable frontend compiler-invocation subsystem for the
// Veyra compiler toolchain.
//
//===----------------------------------------------------------------------===//

#include "veyra/Frontend/CompilerInvocation.h"

namespace veyra {
namespace frontend {

const char *toString(FrontendActionKind kind) noexcept {
  switch (kind) {
  case FrontendActionKind::Invalid:
    return "Invalid";
  case FrontendActionKind::Parse:
    return "Parse";
  case FrontendActionKind::Sema:
    return "Sema";
  case FrontendActionKind::EmitVIR:
    return "EmitVIR";
  case FrontendActionKind::EmitLLVM:
    return "EmitLLVM";
  case FrontendActionKind::EmitObject:
    return "EmitObject";
  case FrontendActionKind::EmitAssembly:
    return "EmitAssembly";
  case FrontendActionKind::EmitExecutable:
    return "EmitExecutable";
  case FrontendActionKind::DumpAST:
    return "DumpAST";
  case FrontendActionKind::DumpTokens:
    return "DumpTokens";
  case FrontendActionKind::PrintDiagnosticsOnly:
    return "PrintDiagnosticsOnly";
  }
  return "Invalid";
}

const char *toString(FrontendInputKind kind) noexcept {
  switch (kind) {
  case FrontendInputKind::Invalid:
    return "Invalid";
  case FrontendInputKind::Source:
    return "Source";
  case FrontendInputKind::VIR:
    return "VIR";
  case FrontendInputKind::LLVMIR:
    return "LLVMIR";
  case FrontendInputKind::Object:
    return "Object";
  }
  return "Invalid";
}

void CompilerInvocation::clear() noexcept {
  ActionKind_ = FrontendActionKind::Invalid;
  Inputs_.clear();
  Output_ = OutputFile();

  ModuleName_.clear();
  TargetTriple_.clear();
  SysRoot_.clear();

  ImportSearchPaths_.clear();
  LibrarySearchPaths_.clear();

  RunParser_ = true;
  RunSema_ = true;
  RunVIRGen_ = true;
  RunLLVMGen_ = true;
  RunCodeGen_ = true;

  DumpTokens_ = false;
  DumpAST_ = false;
  DumpVIR_ = false;
  VerifyVIR_ = true;
  PrintDiagnostics_ = true;

  Optimize_ = false;
  OptimizationLevel_ = 0;
  DebugInfo_ = false;
  SyntaxOnly_ = false;
}

} // namespace frontend
} // namespace veyra