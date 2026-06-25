//===--- Config.h - Compiler Configuration and Default Options ------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public compiler configuration and default option declarations for the Veyra
// compiler toolchain. This subsystem provides stable configuration structures
// and default initialization helpers for language mode, target selection,
// output generation, diagnostics, optimization, and frontend behavior.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_BASIC_CONFIG_H
#define VEYRA_BASIC_CONFIG_H

#include <cstdint>
#include <string>

namespace veyra {
namespace basic {

enum class LanguageMode : std::uint8_t {
  Veyra_0_1 = 0
};

enum class OptimizationLevel : std::uint8_t {
  O0 = 0,
  O1,
  O2,
  O3
};

enum class OutputKind : std::uint8_t {
  None = 0,
  ASTDump,
  VIRDump,
  LLVMIR,
  Assembly,
  Object,
  Executable
};

enum class DiagnosticColorMode : std::uint8_t {
  Auto = 0,
  Always,
  Never
};

struct DiagnosticOptions final {
  bool ShowCategory = true;
  bool ShowID = true;
  bool ShowLocation = true;
  bool WarningsAsErrors = false;
  DiagnosticColorMode ColorMode = DiagnosticColorMode::Auto;
};

struct FrontendOptions final {
  bool ParseOnly = false;
  bool TypeCheckOnly = false;
  bool EmitVIR = false;
  bool EmitLLVMIR = false;
  bool EmitAssembly = false;
  bool EmitObject = false;
  bool EmitExecutable = true;
};

struct TargetOptions final {
  std::string TargetTriple;
  std::string CPU;
  std::string ABI;
};

struct LanguageOptions final {
  LanguageMode Mode = LanguageMode::Veyra_0_1;
  bool EnableExternFunctions = true;
  bool EnablePointerTypes = true;
  bool EnableForEach = true;
  bool EnableSizeof = true;
};

struct CompilerConfig final {
  LanguageOptions Language;
  FrontendOptions Frontend;
  TargetOptions Target;
  DiagnosticOptions Diagnostics;

  OptimizationLevel OptLevel = OptimizationLevel::O0;
  OutputKind RequestedOutput = OutputKind::Executable;

  std::string InputFile;
  std::string OutputFile;
  std::string WorkingDirectory;

  bool DebugInfo = false;
  bool Verbose = false;
};

class Config final {
public:
  [[nodiscard]] static CompilerConfig getDefault();
  [[nodiscard]] static CompilerConfig getParseOnlyDefault();
  [[nodiscard]] static CompilerConfig getTypeCheckOnlyDefault();

  [[nodiscard]] static const char *toString(LanguageMode mode) noexcept;
  [[nodiscard]] static const char *toString(OptimizationLevel level) noexcept;
  [[nodiscard]] static const char *toString(OutputKind kind) noexcept;
  [[nodiscard]] static const char *toString(DiagnosticColorMode mode) noexcept;

  [[nodiscard]] static std::string summarize(const CompilerConfig &config);
};

} // namespace basic
} // namespace veyra

#endif // VEYRA_BASIC_CONFIG_H