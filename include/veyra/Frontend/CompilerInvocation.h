//===--- CompilerInvocation.h - Veyra Frontend Compiler Invocation ---------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public compiler-invocation declarations for the Veyra compiler toolchain.
// This subsystem defines the stable frontend invocation object used to hold
// command-line derived compilation settings, input files, output paths,
// pipeline toggles, and frontend stage selection in a deterministic,
// diagnostics-friendly form.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_FRONTEND_COMPILERINVOCATION_H
#define VEYRA_FRONTEND_COMPILERINVOCATION_H

#include "veyra/Basic/StringRef.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace frontend {

//===----------------------------------------------------------------------===//
// Frontend action kind
//===----------------------------------------------------------------------===//

enum class FrontendActionKind : std::uint8_t {
  Invalid = 0,
  Parse,
  Sema,
  EmitVIR,
  EmitLLVM,
  EmitObject,
  EmitAssembly,
  EmitExecutable,
  DumpAST,
  DumpTokens,
  PrintDiagnosticsOnly
};

[[nodiscard]] const char *toString(FrontendActionKind kind) noexcept;

//===----------------------------------------------------------------------===//
// Frontend input kind
//===----------------------------------------------------------------------===//

enum class FrontendInputKind : std::uint8_t {
  Invalid = 0,
  Source,
  VIR,
  LLVMIR,
  Object
};

[[nodiscard]] const char *toString(FrontendInputKind kind) noexcept;

//===----------------------------------------------------------------------===//
// Input file
//===----------------------------------------------------------------------===//

class InputFile final {
public:
  InputFile() = default;

  explicit InputFile(basic::StringRef path)
      : Path_(path.str()) {}

  InputFile(basic::StringRef path,
            FrontendInputKind kind) noexcept
      : Path_(path.str()),
        Kind_(kind) {}

  [[nodiscard]] basic::StringRef getPath() const noexcept {
    return basic::StringRef(Path_);
  }

  void setPath(basic::StringRef path) {
    Path_ = path.str();
  }

  [[nodiscard]] FrontendInputKind getKind() const noexcept {
    return Kind_;
  }

  void setKind(FrontendInputKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] bool hasPath() const noexcept {
    return !Path_.empty();
  }

  [[nodiscard]] bool isValid() const noexcept {
    return !Path_.empty() && Kind_ != FrontendInputKind::Invalid;
  }

private:
  std::string Path_;
  FrontendInputKind Kind_ = FrontendInputKind::Source;
};

//===----------------------------------------------------------------------===//
// Output file
//===----------------------------------------------------------------------===//

class OutputFile final {
public:
  OutputFile() = default;

  explicit OutputFile(basic::StringRef path)
      : Path_(path.str()) {}

  explicit OutputFile(basic::StringRef path,
                      bool overwrite) noexcept
      : Path_(path.str()),
        Overwrite_(overwrite) {}

  [[nodiscard]] basic::StringRef getPath() const noexcept {
    return basic::StringRef(Path_);
  }

  void setPath(basic::StringRef path) {
    Path_ = path.str();
  }

  [[nodiscard]] bool overwriteEnabled() const noexcept {
    return Overwrite_;
  }

  void setOverwriteEnabled(bool value) noexcept {
    Overwrite_ = value;
  }

  [[nodiscard]] bool hasPath() const noexcept {
    return !Path_.empty();
  }

private:
  std::string Path_;
  bool Overwrite_ = true;
};

//===----------------------------------------------------------------------===//
// Compiler invocation
//===----------------------------------------------------------------------===//

class CompilerInvocation final {
public:
  CompilerInvocation() = default;

  CompilerInvocation(const CompilerInvocation &) = default;
  CompilerInvocation &operator=(const CompilerInvocation &) = default;

  CompilerInvocation(CompilerInvocation &&) noexcept = default;
  CompilerInvocation &operator=(CompilerInvocation &&) noexcept = default;

  ~CompilerInvocation() = default;

  //===--------------------------------------------------------------------===//
  // Action selection
  //===--------------------------------------------------------------------===//

  [[nodiscard]] FrontendActionKind getActionKind() const noexcept {
    return ActionKind_;
  }

  void setActionKind(FrontendActionKind kind) noexcept {
    ActionKind_ = kind;
  }

  [[nodiscard]] bool hasValidAction() const noexcept {
    return ActionKind_ != FrontendActionKind::Invalid;
  }

  //===--------------------------------------------------------------------===//
  // Input files
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const std::vector<InputFile> &getInputs() const noexcept {
    return Inputs_;
  }

  [[nodiscard]] std::vector<InputFile> &getInputs() noexcept {
    return Inputs_;
  }

  void addInput(const InputFile &input) {
    Inputs_.push_back(input);
  }

  void addInput(InputFile &&input) {
    Inputs_.push_back(std::move(input));
  }

  void addInput(basic::StringRef path,
                FrontendInputKind kind = FrontendInputKind::Source) {
    Inputs_.emplace_back(path, kind);
  }

  [[nodiscard]] std::size_t getInputCount() const noexcept {
    return Inputs_.size();
  }

  [[nodiscard]] bool hasInputs() const noexcept {
    return !Inputs_.empty();
  }

  [[nodiscard]] const InputFile *getInput(std::size_t index) const noexcept {
    if (index >= Inputs_.size()) {
      return nullptr;
    }
    return &Inputs_[index];
  }

  [[nodiscard]] InputFile *getInput(std::size_t index) noexcept {
    if (index >= Inputs_.size()) {
      return nullptr;
    }
    return &Inputs_[index];
  }

  void clearInputs() noexcept {
    Inputs_.clear();
  }

  //===--------------------------------------------------------------------===//
  // Output
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const OutputFile &getOutputFile() const noexcept {
    return Output_;
  }

  [[nodiscard]] OutputFile &getOutputFile() noexcept {
    return Output_;
  }

  void setOutputFile(const OutputFile &output) {
    Output_ = output;
  }

  void setOutputFile(OutputFile &&output) {
    Output_ = std::move(output);
  }

  void setOutputPath(basic::StringRef path) {
    Output_.setPath(path);
  }

  [[nodiscard]] bool hasOutputPath() const noexcept {
    return Output_.hasPath();
  }

  [[nodiscard]] basic::StringRef getOutputPath() const noexcept {
    return Output_.getPath();
  }

  //===--------------------------------------------------------------------===//
  // Module / target metadata
  //===--------------------------------------------------------------------===//

  [[nodiscard]] basic::StringRef getModuleName() const noexcept {
    return basic::StringRef(ModuleName_);
  }

  void setModuleName(basic::StringRef moduleName) {
    ModuleName_ = moduleName.str();
  }

  [[nodiscard]] bool hasModuleName() const noexcept {
    return !ModuleName_.empty();
  }

  [[nodiscard]] basic::StringRef getTargetTriple() const noexcept {
    return basic::StringRef(TargetTriple_);
  }

  void setTargetTriple(basic::StringRef targetTriple) {
    TargetTriple_ = targetTriple.str();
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

  //===--------------------------------------------------------------------===//
  // Search paths
  //===--------------------------------------------------------------------===//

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

  //===--------------------------------------------------------------------===//
  // Pipeline toggles
  //===--------------------------------------------------------------------===//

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

  //===--------------------------------------------------------------------===//
  // Diagnostic / dump toggles
  //===--------------------------------------------------------------------===//

  [[nodiscard]] bool dumpTokens() const noexcept {
    return DumpTokens_;
  }

  void setDumpTokens(bool value) noexcept {
    DumpTokens_ = value;
  }

  [[nodiscard]] bool dumpAST() const noexcept {
    return DumpAST_;
  }

  void setDumpAST(bool value) noexcept {
    DumpAST_ = value;
  }

  [[nodiscard]] bool dumpVIR() const noexcept {
    return DumpVIR_;
  }

  void setDumpVIR(bool value) noexcept {
    DumpVIR_ = value;
  }

  [[nodiscard]] bool verifyVIR() const noexcept {
    return VerifyVIR_;
  }

  void setVerifyVIR(bool value) noexcept {
    VerifyVIR_ = value;
  }

  [[nodiscard]] bool printDiagnostics() const noexcept {
    return PrintDiagnostics_;
  }

  void setPrintDiagnostics(bool value) noexcept {
    PrintDiagnostics_ = value;
  }

  //===--------------------------------------------------------------------===//
  // Build-mode toggles
  //===--------------------------------------------------------------------===//

  [[nodiscard]] bool optimizationEnabled() const noexcept {
    return Optimize_;
  }

  void setOptimizationEnabled(bool value) noexcept {
    Optimize_ = value;
  }

  [[nodiscard]] std::uint32_t getOptimizationLevel() const noexcept {
    return OptimizationLevel_;
  }

  void setOptimizationLevel(std::uint32_t level) noexcept {
    OptimizationLevel_ = level;
  }

  [[nodiscard]] bool debugInfoEnabled() const noexcept {
    return DebugInfo_;
  }

  void setDebugInfoEnabled(bool value) noexcept {
    DebugInfo_ = value;
  }

  [[nodiscard]] bool syntaxOnly() const noexcept {
    return SyntaxOnly_;
  }

  void setSyntaxOnly(bool value) noexcept {
    SyntaxOnly_ = value;
  }

  //===--------------------------------------------------------------------===//
  // Validation helpers
  //===--------------------------------------------------------------------===//

  [[nodiscard]] bool empty() const noexcept {
    return Inputs_.empty();
  }

  [[nodiscard]] bool isValid() const noexcept {
    return hasValidAction() && hasInputs();
  }

  void clear() noexcept;

private:
  FrontendActionKind ActionKind_ = FrontendActionKind::Invalid;
  std::vector<InputFile> Inputs_;
  OutputFile Output_;

  std::string ModuleName_;
  std::string TargetTriple_;
  std::string SysRoot_;

  std::vector<std::string> ImportSearchPaths_;
  std::vector<std::string> LibrarySearchPaths_;

  bool RunParser_ = true;
  bool RunSema_ = true;
  bool RunVIRGen_ = true;
  bool RunLLVMGen_ = true;
  bool RunCodeGen_ = true;

  bool DumpTokens_ = false;
  bool DumpAST_ = false;
  bool DumpVIR_ = false;
  bool VerifyVIR_ = true;
  bool PrintDiagnostics_ = true;

  bool Optimize_ = false;
  std::uint32_t OptimizationLevel_ = 0;
  bool DebugInfo_ = false;
  bool SyntaxOnly_ = false;
};

} // namespace frontend
} // namespace veyra

#endif // VEYRA_FRONTEND_COMPILERINVOCATION_H