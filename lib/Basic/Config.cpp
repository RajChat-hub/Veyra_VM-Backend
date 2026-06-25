//===--- Config.cpp - Compiler Configuration and Default Options ----------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation of compiler configuration defaults and configuration summary
// helpers for the Veyra compiler toolchain. This file centralizes practical
// default initialization for language mode, frontend stages, diagnostics,
// target selection, output generation, and optimization behavior.
//
//===----------------------------------------------------------------------===//

#include "veyra/Basic/Config.h"
#include "veyra/Basic/Platform.h"

#include <sstream>

namespace veyra {
namespace basic {

CompilerConfig Config::getDefault() {
  CompilerConfig config;
  config.Target.TargetTriple = PlatformInfo::getDefaultTargetTriple();
  config.RequestedOutput = OutputKind::Executable;
  config.Frontend.EmitExecutable = true;
  return config;
}

CompilerConfig Config::getParseOnlyDefault() {
  CompilerConfig config = getDefault();
  config.Frontend.ParseOnly = true;
  config.Frontend.TypeCheckOnly = false;
  config.Frontend.EmitVIR = false;
  config.Frontend.EmitLLVMIR = false;
  config.Frontend.EmitAssembly = false;
  config.Frontend.EmitObject = false;
  config.Frontend.EmitExecutable = false;
  config.RequestedOutput = OutputKind::None;
  return config;
}

CompilerConfig Config::getTypeCheckOnlyDefault() {
  CompilerConfig config = getDefault();
  config.Frontend.ParseOnly = false;
  config.Frontend.TypeCheckOnly = true;
  config.Frontend.EmitVIR = false;
  config.Frontend.EmitLLVMIR = false;
  config.Frontend.EmitAssembly = false;
  config.Frontend.EmitObject = false;
  config.Frontend.EmitExecutable = false;
  config.RequestedOutput = OutputKind::None;
  return config;
}

const char *Config::toString(LanguageMode mode) noexcept {
  switch (mode) {
  case LanguageMode::Veyra_0_1:
    return "veyra-0.1";
  }
  return "unknown";
}

const char *Config::toString(OptimizationLevel level) noexcept {
  switch (level) {
  case OptimizationLevel::O0:
    return "O0";
  case OptimizationLevel::O1:
    return "O1";
  case OptimizationLevel::O2:
    return "O2";
  case OptimizationLevel::O3:
    return "O3";
  }
  return "unknown";
}

const char *Config::toString(OutputKind kind) noexcept {
  switch (kind) {
  case OutputKind::None:
    return "none";
  case OutputKind::ASTDump:
    return "ast-dump";
  case OutputKind::VIRDump:
    return "vir-dump";
  case OutputKind::LLVMIR:
    return "llvm-ir";
  case OutputKind::Assembly:
    return "assembly";
  case OutputKind::Object:
    return "object";
  case OutputKind::Executable:
    return "executable";
  }
  return "unknown";
}

const char *Config::toString(DiagnosticColorMode mode) noexcept {
  switch (mode) {
  case DiagnosticColorMode::Auto:
    return "auto";
  case DiagnosticColorMode::Always:
    return "always";
  case DiagnosticColorMode::Never:
    return "never";
  }
  return "unknown";
}

std::string Config::summarize(const CompilerConfig &config) {
  std::ostringstream out;

  out << "language=" << toString(config.Language.Mode)
      << ", opt=" << toString(config.OptLevel)
      << ", output=" << toString(config.RequestedOutput)
      << ", target=" << (config.Target.TargetTriple.empty() ? "<unset>" : config.Target.TargetTriple)
      << ", parseOnly=" << (config.Frontend.ParseOnly ? "true" : "false")
      << ", typeCheckOnly=" << (config.Frontend.TypeCheckOnly ? "true" : "false")
      << ", emitVIR=" << (config.Frontend.EmitVIR ? "true" : "false")
      << ", emitLLVMIR=" << (config.Frontend.EmitLLVMIR ? "true" : "false")
      << ", emitAsm=" << (config.Frontend.EmitAssembly ? "true" : "false")
      << ", emitObj=" << (config.Frontend.EmitObject ? "true" : "false")
      << ", emitExe=" << (config.Frontend.EmitExecutable ? "true" : "false")
      << ", warningsAsErrors=" << (config.Diagnostics.WarningsAsErrors ? "true" : "false")
      << ", diagColor=" << toString(config.Diagnostics.ColorMode)
      << ", debugInfo=" << (config.DebugInfo ? "true" : "false")
      << ", verbose=" << (config.Verbose ? "true" : "false");

  return out.str();
}

} // namespace basic
} // namespace veyra