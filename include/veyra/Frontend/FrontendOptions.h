//===--- FrontendOptions.h - Veyra Frontend Option Structures --------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public frontend-option declarations for the Veyra compiler toolchain.
// This subsystem defines stable option structures used by the frontend layer
// to represent language, diagnostic, code-generation, output, and pipeline
// settings in a deterministic and diagnostics-friendly form.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_FRONTEND_FRONTENDOPTIONS_H
#define VEYRA_FRONTEND_FRONTENDOPTIONS_H

#include "veyra/Basic/StringRef.h"
#include "veyra/Frontend/CompilerInvocation.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace frontend {

//===----------------------------------------------------------------------===//
// Language mode
//===----------------------------------------------------------------------===//

enum class LanguageMode : std::uint8_t {
  Invalid = 0,
  Veyra,
  VeyraModule,
  VeyraScript
};

[[nodiscard]] const char *toString(LanguageMode mode) noexcept;

//===----------------------------------------------------------------------===//
// Diagnostic format
//===----------------------------------------------------------------------===//

enum class DiagnosticOutputKind : std::uint8_t {
  Invalid = 0,
  Text,
  ColoredText,
  JSON
};

[[nodiscard]] const char *toString(DiagnosticOutputKind kind) noexcept;

//===----------------------------------------------------------------------===//
// Output kind
//===----------------------------------------------------------------------===//

enum class FrontendOutputKind : std::uint8_t {
  Invalid = 0,
  None,
  Tokens,
  AST,
  VIR,
  LLVMIR,
  Assembly,
  Object,
  Executable
};

[[nodiscard]] const char *toString(FrontendOutputKind kind) noexcept;

//===----------------------------------------------------------------------===//
// Language options
//===----------------------------------------------------------------------===//

class LanguageOptions final {
public:
  LanguageOptions() = default;

  [[nodiscard]] LanguageMode getLanguageMode() const noexcept {
    return Mode_;
  }

  void setLanguageMode(LanguageMode mode) noexcept {
    Mode_ = mode;
  }

  [[nodiscard]] bool allowExperimentalFeatures() const noexcept {
    return AllowExperimentalFeatures_;
  }

  void setAllowExperimentalFeatures(bool value) noexcept {
    AllowExperimentalFeatures_ = value;
  }

  [[nodiscard]] bool enableStdlibImport() const noexcept {
    return EnableStdlibImport_;
  }

  void setEnableStdlibImport(bool value) noexcept {
    EnableStdlibImport_ = value;
  }

  [[nodiscard]] bool enableBuiltinPrelude() const noexcept {
    return EnableBuiltinPrelude_;
  }

  void setEnableBuiltinPrelude(bool value) noexcept {
    EnableBuiltinPrelude_ = value;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Mode_ != LanguageMode::Invalid;
  }

  void clear() noexcept {
    Mode_ = LanguageMode::Veyra;
    AllowExperimentalFeatures_ = false;
    EnableStdlibImport_ = true;
    EnableBuiltinPrelude_ = true;
  }

private:
  LanguageMode Mode_ = LanguageMode::Veyra;
  bool AllowExperimentalFeatures_ = false;
  bool EnableStdlibImport_ = true;
  bool EnableBuiltinPrelude_ = true;
};

//===----------------------------------------------------------------------===//
// Diagnostic options
//===----------------------------------------------------------------------===//

class DiagnosticOptions final {
public:
  DiagnosticOptions() = default;

  [[nodiscard]] DiagnosticOutputKind getOutputKind() const noexcept {
    return OutputKind_;
  }

  void setOutputKind(DiagnosticOutputKind kind) noexcept {
    OutputKind_ = kind;
  }

  [[nodiscard]] bool showColors() const noexcept {
    return ShowColors_;
  }

  void setShowColors(bool value) noexcept {
    ShowColors_ = value;
  }

  [[nodiscard]] bool showColumnNumbers() const noexcept {
    return ShowColumnNumbers_;
  }

  void setShowColumnNumbers(bool value) noexcept {
    ShowColumnNumbers_ = value;
  }

  [[nodiscard]] bool showSourceRanges() const noexcept {
    return ShowSourceRanges_;
  }

  void setShowSourceRanges(bool value) noexcept {
    ShowSourceRanges_ = value;
  }

  [[nodiscard]] bool warningsAsErrors() const noexcept {
    return WarningsAsErrors_;
  }

  void setWarningsAsErrors(bool value) noexcept {
    WarningsAsErrors_ = value;
  }

  [[nodiscard]] bool suppressWarnings() const noexcept {
    return SuppressWarnings_;
  }

  void setSuppressWarnings(bool value) noexcept {
    SuppressWarnings_ = value;
  }

  [[nodiscard]] bool printDiagnostics() const noexcept {
    return PrintDiagnostics_;
  }

  void setPrintDiagnostics(bool value) noexcept {
    PrintDiagnostics_ = value;
  }

  void clear() noexcept {
    OutputKind_ = DiagnosticOutputKind::Text;
    ShowColors_ = true;
    ShowColumnNumbers_ = true;
    ShowSourceRanges_ = false;
    WarningsAsErrors_ = false;
    SuppressWarnings_ = false;
    PrintDiagnostics_ = true;
  }

private:
  DiagnosticOutputKind OutputKind_ = DiagnosticOutputKind::Text;
  bool ShowColors_ = true;
  bool ShowColumnNumbers_ = true;
  bool ShowSourceRanges_ = false;
  bool WarningsAsErrors_ = false;
  bool SuppressWarnings_ = false;
  bool PrintDiagnostics_ = true;
};

//===----------------------------------------------------------------------===//
// Code generation options
//===----------------------------------------------------------------------===//

class CodeGenOptions final {
public:
  CodeGenOptions() = default;

  [[nodiscard]] bool optimizationEnabled() const noexcept {
    return OptimizationEnabled_;
  }

  void setOptimizationEnabled(bool value) noexcept {
    OptimizationEnabled_ = value;
  }

  [[nodiscard]] std::uint32_t getOptimizationLevel() const noexcept {
    return OptimizationLevel_;
  }

  void setOptimizationLevel(std::uint32_t level) noexcept {
    OptimizationLevel_ = level;
  }

  [[nodiscard]] bool debugInfoEnabled() const noexcept {
    return DebugInfoEnabled_;
  }

  void setDebugInfoEnabled(bool value) noexcept {
    DebugInfoEnabled_ = value;
  }

  [[nodiscard]] bool positionIndependentCodeEnabled() const noexcept {
    return PositionIndependentCodeEnabled_;
  }

  void setPositionIndependentCodeEnabled(bool value) noexcept {
    PositionIndependentCodeEnabled_ = value;
  }

  [[nodiscard]] bool emitAssertions() const noexcept {
    return EmitAssertions_;
  }

  void setEmitAssertions(bool value) noexcept {
    EmitAssertions_ = value;
  }

  void clear() noexcept {
    OptimizationEnabled_ = false;
    OptimizationLevel_ = 0;
    DebugInfoEnabled_ = false;
    PositionIndependentCodeEnabled_ = false;
    EmitAssertions_ = false;
  }

private:
  bool OptimizationEnabled_ = false;
  std::uint32_t OptimizationLevel_ = 0;
  bool DebugInfoEnabled_ = false;
  bool PositionIndependentCodeEnabled_ = false;
  bool EmitAssertions_ = false;
};

//===----------------------------------------------------------------------===//
// Output options
//===----------------------------------------------------------------------===//

class OutputOptions final {
public:
  OutputOptions() = default;

  [[nodiscard]] FrontendOutputKind getOutputKind() const noexcept {
    return Kind_;
  }

  void setOutputKind(FrontendOutputKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] basic::StringRef getOutputPath() const noexcept {
    return basic::StringRef(OutputPath_);
  }

  void setOutputPath(basic::StringRef path) {
    OutputPath_ = path.str();
  }

  [[nodiscard]] bool hasOutputPath() const noexcept {
    return !OutputPath_.empty();
  }

  [[nodiscard]] bool overwriteEnabled() const noexcept {
    return OverwriteEnabled_;
  }

  void setOverwriteEnabled(bool value) noexcept {
    OverwriteEnabled_ = value;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Kind_ != FrontendOutputKind::Invalid;
  }

  void clear() noexcept {
    Kind_ = FrontendOutputKind::None;
    OutputPath_.clear();
    OverwriteEnabled_ = true;
  }

private:
  FrontendOutputKind Kind_ = FrontendOutputKind::None;
  std::string OutputPath_;
  bool OverwriteEnabled_ = true;
};

//===----------------------------------------------------------------------===//
// Pipeline options
//===----------------------------------------------------------------------===//

class PipelineOptions final {
public:
  PipelineOptions() = default;

  [[nodiscard]] bool runLexer() const noexcept {
    return RunLexer_;
  }

  void setRunLexer(bool value) noexcept {
    RunLexer_ = value;
  }

  [[nodiscard]] bool runParser() const noexcept {
    return RunParser_;
  }

  void setRunParser(bool value) noexcept {
    RunParser_ = value;
  }

  [[nodiscard]] bool runSema() const noexcept {
    return RunSema_;
  }

  void setRunSema(bool value) noexcept {
    RunSema_ = value;
  }

  [[nodiscard]] bool runVIRGen() const noexcept {
    return RunVIRGen_;
  }

  void setRunVIRGen(bool value) noexcept {
    RunVIRGen_ = value;
  }

  [[nodiscard]] bool runLLVMGen() const noexcept {
    return RunLLVMGen_;
  }

  void setRunLLVMGen(bool value) noexcept {
    RunLLVMGen_ = value;
  }

  [[nodiscard]] bool runCodeGen() const noexcept {
    return RunCodeGen_;
  }

  void setRunCodeGen(bool value) noexcept {
    RunCodeGen_ = value;
  }

  [[nodiscard]] bool syntaxOnly() const noexcept {
    return SyntaxOnly_;
  }

  void setSyntaxOnly(bool value) noexcept {
    SyntaxOnly_ = value;
  }

  void clear() noexcept {
    RunLexer_ = true;
    RunParser_ = true;
    RunSema_ = true;
    RunVIRGen_ = true;
    RunLLVMGen_ = true;
    RunCodeGen_ = true;
    SyntaxOnly_ = false;
  }

private:
  bool RunLexer_ = true;
  bool RunParser_ = true;
  bool RunSema_ = true;
  bool RunVIRGen_ = true;
  bool RunLLVMGen_ = true;
  bool RunCodeGen_ = true;
  bool SyntaxOnly_ = false;
};

//===----------------------------------------------------------------------===//
// Frontend options aggregate
//===----------------------------------------------------------------------===//

class FrontendOptions final {
public:
  FrontendOptions() = default;

  [[nodiscard]] const LanguageOptions &getLanguageOptions() const noexcept {
    return LanguageOpts_;
  }

  [[nodiscard]] LanguageOptions &getLanguageOptions() noexcept {
    return LanguageOpts_;
  }

  void setLanguageOptions(const LanguageOptions &opts) {
    LanguageOpts_ = opts;
  }

  [[nodiscard]] const DiagnosticOptions &getDiagnosticOptions() const noexcept {
    return DiagnosticOpts_;
  }

  [[nodiscard]] DiagnosticOptions &getDiagnosticOptions() noexcept {
    return DiagnosticOpts_;
  }

  void setDiagnosticOptions(const DiagnosticOptions &opts) {
    DiagnosticOpts_ = opts;
  }

  [[nodiscard]] const CodeGenOptions &getCodeGenOptions() const noexcept {
    return CodeGenOpts_;
  }

  [[nodiscard]] CodeGenOptions &getCodeGenOptions() noexcept {
    return CodeGenOpts_;
  }

  void setCodeGenOptions(const CodeGenOptions &opts) {
    CodeGenOpts_ = opts;
  }

  [[nodiscard]] const OutputOptions &getOutputOptions() const noexcept {
    return OutputOpts_;
  }

  [[nodiscard]] OutputOptions &getOutputOptions() noexcept {
    return OutputOpts_;
  }

  void setOutputOptions(const OutputOptions &opts) {
    OutputOpts_ = opts;
  }

  [[nodiscard]] const PipelineOptions &getPipelineOptions() const noexcept {
    return PipelineOpts_;
  }

  [[nodiscard]] PipelineOptions &getPipelineOptions() noexcept {
    return PipelineOpts_;
  }

  void setPipelineOptions(const PipelineOptions &opts) {
    PipelineOpts_ = opts;
  }

  [[nodiscard]] const std::vector<std::string> &getImportSearchPaths() const noexcept {
    return ImportSearchPaths_;
  }

  [[nodiscard]] std::vector<std::string> &getImportSearchPaths() noexcept {
    return ImportSearchPaths_;
  }

  void addImportSearchPath(basic::StringRef path) {
    ImportSearchPaths_.push_back(path.str());
  }

  void clearImportSearchPaths() noexcept {
    ImportSearchPaths_.clear();
  }

  [[nodiscard]] const std::vector<std::string> &getLibrarySearchPaths() const noexcept {
    return LibrarySearchPaths_;
  }

  [[nodiscard]] std::vector<std::string> &getLibrarySearchPaths() noexcept {
    return LibrarySearchPaths_;
  }

  void addLibrarySearchPath(basic::StringRef path) {
    LibrarySearchPaths_.push_back(path.str());
  }

  void clearLibrarySearchPaths() noexcept {
    LibrarySearchPaths_.clear();
  }

  [[nodiscard]] basic::StringRef getTargetTriple() const noexcept {
    return basic::StringRef(TargetTriple_);
  }

  void setTargetTriple(basic::StringRef triple) {
    TargetTriple_ = triple.str();
  }

  [[nodiscard]] bool hasTargetTriple() const noexcept {
    return !TargetTriple_.empty();
  }

  [[nodiscard]] basic::StringRef getSysRoot() const noexcept {
    return basic::StringRef(SysRoot_);
  }

  void setSysRoot(basic::StringRef sysRoot) {
    SysRoot_ = sysRoot.str();
  }

  [[nodiscard]] bool hasSysRoot() const noexcept {
    return !SysRoot_.empty();
  }

  [[nodiscard]] basic::StringRef getModuleName() const noexcept {
    return basic::StringRef(ModuleName_);
  }

  void setModuleName(basic::StringRef moduleName) {
    ModuleName_ = moduleName.str();
  }

  [[nodiscard]] bool hasModuleName() const noexcept {
    return !ModuleName_.empty();
  }

  [[nodiscard]] bool empty() const noexcept {
    return ImportSearchPaths_.empty() &&
           LibrarySearchPaths_.empty() &&
           TargetTriple_.empty() &&
           SysRoot_.empty() &&
           ModuleName_.empty();
  }

  void clear() noexcept {
    LanguageOpts_.clear();
    DiagnosticOpts_.clear();
    CodeGenOpts_.clear();
    OutputOpts_.clear();
    PipelineOpts_.clear();
    ImportSearchPaths_.clear();
    LibrarySearchPaths_.clear();
    TargetTriple_.clear();
    SysRoot_.clear();
    ModuleName_.clear();
  }

  void applyInvocation(const CompilerInvocation &invocation) {
    ModuleName_ = invocation.getModuleName().str();
    TargetTriple_ = invocation.getTargetTriple().str();
    SysRoot_ = invocation.getSysRoot().str();

    ImportSearchPaths_ = invocation.getImportSearchPaths();
    LibrarySearchPaths_ = invocation.getLibrarySearchPaths();

    PipelineOpts_.setRunParser(invocation.runParser());
    PipelineOpts_.setRunSema(invocation.runSema());
    PipelineOpts_.setRunVIRGen(invocation.runVIRGen());
    PipelineOpts_.setRunLLVMGen(invocation.runLLVMGen());
    PipelineOpts_.setRunCodeGen(invocation.runCodeGen());
    PipelineOpts_.setSyntaxOnly(invocation.syntaxOnly());

    DiagnosticOpts_.setPrintDiagnostics(invocation.printDiagnostics());

    CodeGenOpts_.setOptimizationEnabled(invocation.optimizationEnabled());
    CodeGenOpts_.setOptimizationLevel(invocation.getOptimizationLevel());
    CodeGenOpts_.setDebugInfoEnabled(invocation.debugInfoEnabled());

    OutputOpts_.setOutputPath(invocation.getOutputPath());
    OutputOpts_.setOverwriteEnabled(
        invocation.getOutputFile().overwriteEnabled());

    if (invocation.dumpTokens()) {
      OutputOpts_.setOutputKind(FrontendOutputKind::Tokens);
    } else if (invocation.dumpAST()) {
      OutputOpts_.setOutputKind(FrontendOutputKind::AST);
    } else if (invocation.dumpVIR()) {
      OutputOpts_.setOutputKind(FrontendOutputKind::VIR);
    } else {
      switch (invocation.getActionKind()) {
      case FrontendActionKind::Parse:
      case FrontendActionKind::Sema:
        OutputOpts_.setOutputKind(FrontendOutputKind::None);
        break;
      case FrontendActionKind::EmitVIR:
        OutputOpts_.setOutputKind(FrontendOutputKind::VIR);
        break;
      case FrontendActionKind::EmitLLVM:
        OutputOpts_.setOutputKind(FrontendOutputKind::LLVMIR);
        break;
      case FrontendActionKind::EmitObject:
        OutputOpts_.setOutputKind(FrontendOutputKind::Object);
        break;
      case FrontendActionKind::EmitAssembly:
        OutputOpts_.setOutputKind(FrontendOutputKind::Assembly);
        break;
      case FrontendActionKind::EmitExecutable:
        OutputOpts_.setOutputKind(FrontendOutputKind::Executable);
        break;
      case FrontendActionKind::DumpAST:
        OutputOpts_.setOutputKind(FrontendOutputKind::AST);
        break;
      case FrontendActionKind::DumpTokens:
        OutputOpts_.setOutputKind(FrontendOutputKind::Tokens);
        break;
      case FrontendActionKind::PrintDiagnosticsOnly:
        OutputOpts_.setOutputKind(FrontendOutputKind::None);
        break;
      case FrontendActionKind::Invalid:
      default:
        OutputOpts_.setOutputKind(FrontendOutputKind::Invalid);
        break;
      }
    }
  }

private:
  LanguageOptions LanguageOpts_;
  DiagnosticOptions DiagnosticOpts_;
  CodeGenOptions CodeGenOpts_;
  OutputOptions OutputOpts_;
  PipelineOptions PipelineOpts_;

  std::vector<std::string> ImportSearchPaths_;
  std::vector<std::string> LibrarySearchPaths_;

  std::string TargetTriple_;
  std::string SysRoot_;
  std::string ModuleName_;
};

} // namespace frontend
} // namespace veyra

#endif // VEYRA_FRONTEND_FRONTENDOPTIONS_H