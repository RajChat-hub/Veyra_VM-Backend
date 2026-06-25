//===--- DriverOptions.h - Veyra Driver Option Structures ------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public driver-option declarations for the Veyra compiler toolchain.
// This subsystem defines stable driver option structures used by the top-level
// driver to represent command-line intent, input/output settings, frontend /
// backend stage selection, toolchain hints, and execution toggles in a
// deterministic, diagnostics-friendly form.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_DRIVER_DRIVEROPTIONS_H
#define VEYRA_DRIVER_DRIVEROPTIONS_H

#include "veyra/Basic/StringRef.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace driver {

//===----------------------------------------------------------------------===//
// Driver action kind
//===----------------------------------------------------------------------===//

enum class DriverActionKind : std::uint8_t {
  Invalid = 0,
  Parse,
  Sema,
  EmitVIR,
  EmitLLVM,
  EmitAssembly,
  EmitObject,
  EmitExecutable,
  DumpAST,
  DumpTokens,
  Interpret,
  PrintVersion,
  PrintHelp
};

[[nodiscard]] const char *toString(DriverActionKind kind) noexcept;

//===----------------------------------------------------------------------===//
// Driver input kind
//===----------------------------------------------------------------------===//

enum class DriverInputKind : std::uint8_t {
  Invalid = 0,
  Source,
  VIR,
  LLVMIR,
  Object,
  Assembly
};

[[nodiscard]] const char *toString(DriverInputKind kind) noexcept;

//===----------------------------------------------------------------------===//
// Driver output kind
//===----------------------------------------------------------------------===//

enum class DriverOutputKind : std::uint8_t {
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

[[nodiscard]] const char *toString(DriverOutputKind kind) noexcept;

//===----------------------------------------------------------------------===//
// Driver input file
//===----------------------------------------------------------------------===//

class DriverInputFile final {
public:
  DriverInputFile() = default;

  explicit DriverInputFile(basic::StringRef path)
      : Path_(path.str()) {}

  DriverInputFile(basic::StringRef path,
                  DriverInputKind kind) noexcept
      : Path_(path.str()),
        Kind_(kind) {}

  [[nodiscard]] basic::StringRef getPath() const noexcept {
    return basic::StringRef(Path_);
  }

  void setPath(basic::StringRef path) {
    Path_ = path.str();
  }

  [[nodiscard]] DriverInputKind getKind() const noexcept {
    return Kind_;
  }

  void setKind(DriverInputKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] bool isPrimary() const noexcept {
    return Primary_;
  }

  void setPrimary(bool value) noexcept {
    Primary_ = value;
  }

  [[nodiscard]] bool hasPath() const noexcept {
    return !Path_.empty();
  }

  [[nodiscard]] bool isValid() const noexcept {
    return !Path_.empty() && Kind_ != DriverInputKind::Invalid;
  }

private:
  std::string Path_;
  DriverInputKind Kind_ = DriverInputKind::Source;
  bool Primary_ = false;
};

//===----------------------------------------------------------------------===//
// Driver output file
//===----------------------------------------------------------------------===//

class DriverOutputFile final {
public:
  DriverOutputFile() = default;

  explicit DriverOutputFile(basic::StringRef path)
      : Path_(path.str()) {}

  DriverOutputFile(basic::StringRef path,
                   DriverOutputKind kind) noexcept
      : Path_(path.str()),
        Kind_(kind) {}

  [[nodiscard]] basic::StringRef getPath() const noexcept {
    return basic::StringRef(Path_);
  }

  void setPath(basic::StringRef path) {
    Path_ = path.str();
  }

  [[nodiscard]] DriverOutputKind getKind() const noexcept {
    return Kind_;
  }

  void setKind(DriverOutputKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] bool overwriteEnabled() const noexcept {
    return Overwrite_ ;
  }

  void setOverwriteEnabled(bool value) noexcept {
    Overwrite_ = value;
  }

  [[nodiscard]] bool temporary() const noexcept {
    return Temporary_;
  }

  void setTemporary(bool value) noexcept {
    Temporary_ = value;
  }

  [[nodiscard]] bool hasPath() const noexcept {
    return !Path_.empty();
  }

  [[nodiscard]] bool isValid() const noexcept {
    return !Path_.empty() && Kind_ != DriverOutputKind::Invalid;
  }

private:
  std::string Path_;
  DriverOutputKind Kind_ = DriverOutputKind::Executable;
  bool Overwrite_ = true;
  bool Temporary_ = false;
};

//===----------------------------------------------------------------------===//
// Driver options
//===----------------------------------------------------------------------===//

class DriverOptions final {
public:
  DriverOptions() = default;

  DriverOptions(const DriverOptions &) = default;
  DriverOptions &operator=(const DriverOptions &) = default;

  DriverOptions(DriverOptions &&) noexcept = default;
  DriverOptions &operator=(DriverOptions &&) noexcept = default;

  ~DriverOptions() = default;

  //===--------------------------------------------------------------------===//
  // Action / mode
  //===--------------------------------------------------------------------===//

  [[nodiscard]] DriverActionKind getActionKind() const noexcept {
    return ActionKind_;
  }

  void setActionKind(DriverActionKind kind) noexcept {
    ActionKind_ = kind;
  }

  [[nodiscard]] bool hasValidActionKind() const noexcept {
    return ActionKind_ != DriverActionKind::Invalid;
  }

  [[nodiscard]] DriverOutputKind getRequestedOutputKind() const noexcept {
    return RequestedOutputKind_;
  }

  void setRequestedOutputKind(DriverOutputKind kind) noexcept {
    RequestedOutputKind_ = kind;
  }

  [[nodiscard]] bool hasValidRequestedOutputKind() const noexcept {
    return RequestedOutputKind_ != DriverOutputKind::Invalid;
  }

  //===--------------------------------------------------------------------===//
  // Inputs
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const std::vector<DriverInputFile> &getInputs() const noexcept {
    return Inputs_;
  }

  [[nodiscard]] std::vector<DriverInputFile> &getInputs() noexcept {
    return Inputs_;
  }

  void addInput(const DriverInputFile &input) {
    Inputs_.push_back(input);
  }

  void addInput(DriverInputFile &&input) {
    Inputs_.push_back(std::move(input));
  }

  void addInput(basic::StringRef path,
                DriverInputKind kind = DriverInputKind::Source) {
    Inputs_.emplace_back(path, kind);
  }

  void clearInputs() noexcept {
    Inputs_.clear();
  }

  [[nodiscard]] std::size_t getInputCount() const noexcept {
    return Inputs_.size();
  }

  [[nodiscard]] bool hasInputs() const noexcept {
    return !Inputs_.empty();
  }

  [[nodiscard]] const DriverInputFile *getInput(std::size_t index) const noexcept {
    if (index >= Inputs_.size()) {
      return nullptr;
    }
    return &Inputs_[index];
  }

  [[nodiscard]] DriverInputFile *getInput(std::size_t index) noexcept {
    if (index >= Inputs_.size()) {
      return nullptr;
    }
    return &Inputs_[index];
  }

  //===--------------------------------------------------------------------===//
  // Output
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const DriverOutputFile &getOutputFile() const noexcept {
    return Output_;
  }

  [[nodiscard]] DriverOutputFile &getOutputFile() noexcept {
    return Output_;
  }

  void setOutputFile(const DriverOutputFile &output) {
    Output_ = output;
  }

  void setOutputFile(DriverOutputFile &&output) {
    Output_ = std::move(output);
  }

  void setOutputPath(basic::StringRef path) {
    Output_.setPath(path);
  }

  [[nodiscard]] basic::StringRef getOutputPath() const noexcept {
    return Output_.getPath();
  }

  [[nodiscard]] bool hasOutputPath() const noexcept {
    return Output_.hasPath();
  }

  //===--------------------------------------------------------------------===//
  // Module / target metadata
  //===--------------------------------------------------------------------===//

  [[nodiscard]] basic::StringRef getModuleName() const noexcept {
    return basic::StringRef(ModuleName_);
  }

  void setModuleName(basic::StringRef name) {
    ModuleName_ = name.str();
  }

  [[nodiscard]] bool hasModuleName() const noexcept {
    return !ModuleName_.empty();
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

  [[nodiscard]] basic::StringRef getWorkingDirectory() const noexcept {
    return basic::StringRef(WorkingDirectory_);
  }

  void setWorkingDirectory(basic::StringRef path) {
    WorkingDirectory_ = path.str();
  }

  [[nodiscard]] bool hasWorkingDirectory() const noexcept {
    return !WorkingDirectory_.empty();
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

  [[nodiscard]] const std::vector<std::string> &getIncludeSearchPaths() const noexcept {
    return IncludeSearchPaths_;
  }

  [[nodiscard]] std::vector<std::string> &getIncludeSearchPaths() noexcept {
    return IncludeSearchPaths_;
  }

  void addIncludeSearchPath(basic::StringRef path) {
    IncludeSearchPaths_.push_back(path.str());
  }

  void clearIncludeSearchPaths() noexcept {
    IncludeSearchPaths_.clear();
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

  [[nodiscard]] const std::vector<std::string> &getLinkLibraries() const noexcept {
    return LinkLibraries_;
  }

  [[nodiscard]] std::vector<std::string> &getLinkLibraries() noexcept {
    return LinkLibraries_;
  }

  void addLinkLibrary(basic::StringRef name) {
    LinkLibraries_.push_back(name.str());
  }

  void clearLinkLibraries() noexcept {
    LinkLibraries_.clear();
  }

  //===--------------------------------------------------------------------===//
  // Optimization / debug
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

  [[nodiscard]] bool positionIndependentCodeEnabled() const noexcept {
    return PositionIndependentCode_;
  }

  void setPositionIndependentCodeEnabled(bool value) noexcept {
    PositionIndependentCode_ = value;
  }

  //===--------------------------------------------------------------------===//
  // Pipeline toggles
  //===--------------------------------------------------------------------===//

  [[nodiscard]] bool syntaxOnly() const noexcept {
    return SyntaxOnly_;
  }

  void setSyntaxOnly(bool value) noexcept {
    SyntaxOnly_ = value;
  }

  [[nodiscard]] bool emitLLVMIR() const noexcept {
    return EmitLLVMIR_;
  }

  void setEmitLLVMIR(bool value) noexcept {
    EmitLLVMIR_ = value;
  }

  [[nodiscard]] bool emitAssembly() const noexcept {
    return EmitAssembly_;
  }

  void setEmitAssembly(bool value) noexcept {
    EmitAssembly_ = value;
  }

  [[nodiscard]] bool emitObject() const noexcept {
    return EmitObject_;
  }

  void setEmitObject(bool value) noexcept {
    EmitObject_ = value;
  }

  [[nodiscard]] bool emitExecutable() const noexcept {
    return EmitExecutable_;
  }

  void setEmitExecutable(bool value) noexcept {
    EmitExecutable_ = value;
  }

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

  [[nodiscard]] bool emitVIR() const noexcept {
    return EmitVIR_;
  }

  void setEmitVIR(bool value) noexcept {
    EmitVIR_ = value;
  }

  [[nodiscard]] bool interpret() const noexcept {
    return Interpret_;
  }

  void setInterpret(bool value) noexcept {
    Interpret_ = value;
  }

  //===--------------------------------------------------------------------===//
  // Diagnostic toggles
  //===--------------------------------------------------------------------===//

  [[nodiscard]] bool printDiagnostics() const noexcept {
    return PrintDiagnostics_;
  }

  void setPrintDiagnostics(bool value) noexcept {
    PrintDiagnostics_ = value;
  }

  [[nodiscard]] bool showColors() const noexcept {
    return ShowColors_;
  }

  void setShowColors(bool value) noexcept {
    ShowColors_ = value;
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

  [[nodiscard]] bool verbose() const noexcept {
    return Verbose_;
  }

  void setVerbose(bool value) noexcept {
    Verbose_ = value;
  }

  //===--------------------------------------------------------------------===//
  // Help / version toggles
  //===--------------------------------------------------------------------===//

  [[nodiscard]] bool printVersion() const noexcept {
    return PrintVersion_;
  }

  void setPrintVersion(bool value) noexcept {
    PrintVersion_ = value;
  }

  [[nodiscard]] bool printHelp() const noexcept {
    return PrintHelp_;
  }

  void setPrintHelp(bool value) noexcept {
    PrintHelp_ = value;
  }

  //===--------------------------------------------------------------------===//
  // Validation / maintenance
  //===--------------------------------------------------------------------===//

  [[nodiscard]] bool empty() const noexcept {
    return Inputs_.empty() &&
           Output_.getPath().empty() &&
           ModuleName_.empty() &&
           TargetTriple_.empty() &&
           SysRoot_.empty() &&
           WorkingDirectory_.empty() &&
           ImportSearchPaths_.empty() &&
           IncludeSearchPaths_.empty() &&
           LibrarySearchPaths_.empty() &&
           LinkLibraries_.empty();
  }

  [[nodiscard]] bool isValid() const noexcept {
    if (!hasValidActionKind()) {
      return false;
    }

    switch (ActionKind_) {
    case DriverActionKind::PrintVersion:
    case DriverActionKind::PrintHelp:
      return true;
    case DriverActionKind::Interpret:
      return hasInputs();
    case DriverActionKind::Parse:
    case DriverActionKind::Sema:
    case DriverActionKind::EmitVIR:
    case DriverActionKind::EmitLLVM:
    case DriverActionKind::EmitAssembly:
    case DriverActionKind::EmitObject:
    case DriverActionKind::EmitExecutable:
    case DriverActionKind::DumpAST:
    case DriverActionKind::DumpTokens:
      return hasInputs();
    case DriverActionKind::Invalid:
    default:
      return false;
    }
  }

  void clear() noexcept {
    ActionKind_ = DriverActionKind::Invalid;
    RequestedOutputKind_ = DriverOutputKind::None;

    Inputs_.clear();
    Output_ = DriverOutputFile();

    ModuleName_.clear();
    TargetTriple_.clear();
    SysRoot_.clear();
    WorkingDirectory_.clear();

    ImportSearchPaths_.clear();
    IncludeSearchPaths_.clear();
    LibrarySearchPaths_.clear();
    LinkLibraries_.clear();

    Optimize_ = false;
    OptimizationLevel_ = 0;
    DebugInfo_ = false;
    PositionIndependentCode_ = false;

    SyntaxOnly_ = false;
    EmitLLVMIR_ = false;
    EmitAssembly_ = false;
    EmitObject_ = false;
    EmitExecutable_ = false;
    DumpTokens_ = false;
    DumpAST_ = false;
    EmitVIR_ = false;
    Interpret_ = false;

    PrintDiagnostics_ = true;
    ShowColors_ = true;
    WarningsAsErrors_ = false;
    SuppressWarnings_ = false;
    Verbose_ = false;

    PrintVersion_ = false;
    PrintHelp_ = false;
  }

private:
  DriverActionKind ActionKind_ = DriverActionKind::Invalid;
  DriverOutputKind RequestedOutputKind_ = DriverOutputKind::None;

  std::vector<DriverInputFile> Inputs_;
  DriverOutputFile Output_;

  std::string ModuleName_;
  std::string TargetTriple_;
  std::string SysRoot_;
  std::string WorkingDirectory_;

  std::vector<std::string> ImportSearchPaths_;
  std::vector<std::string> IncludeSearchPaths_;
  std::vector<std::string> LibrarySearchPaths_;
  std::vector<std::string> LinkLibraries_;

  bool Optimize_ = false;
  std::uint32_t OptimizationLevel_ = 0;
  bool DebugInfo_ = false;
  bool PositionIndependentCode_ = false;

  bool SyntaxOnly_ = false;
  bool EmitLLVMIR_ = false;
  bool EmitAssembly_ = false;
  bool EmitObject_ = false;
  bool EmitExecutable_ = false;
  bool DumpTokens_ = false;
  bool DumpAST_ = false;
  bool EmitVIR_ = false;
  bool Interpret_ = false;

  bool PrintDiagnostics_ = true;
  bool ShowColors_ = true;
  bool WarningsAsErrors_ = false;
  bool SuppressWarnings_ = false;
  bool Verbose_ = false;

  bool PrintVersion_ = false;
  bool PrintHelp_ = false;
};

} // namespace driver
} // namespace veyra

#endif // VEYRA_DRIVER_DRIVEROPTIONS_H