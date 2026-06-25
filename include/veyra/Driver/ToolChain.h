//===--- ToolChain.h - Veyra Toolchain Selection and Execution -------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public toolchain declarations for the Veyra compiler toolchain.
// This subsystem defines stable toolchain structures used by the driver to
// describe host/target tool selections, executable paths, platform defaults,
// and job-execution helpers in a deterministic, diagnostics-friendly form.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_DRIVER_TOOLCHAIN_H
#define VEYRA_DRIVER_TOOLCHAIN_H

#include "veyra/Basic/Diagnostics.h"
#include "veyra/Basic/StringRef.h"
#include "veyra/Driver/DriverOptions.h"
#include "veyra/Driver/Job.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace veyra {
namespace driver {

//===----------------------------------------------------------------------===//
// Toolchain kind
//===----------------------------------------------------------------------===//

enum class ToolChainKind : std::uint8_t {
  Invalid = 0,
  Generic,
  GNU,
  Clang,
  MSVC,
  MinGW,
  Custom
};

[[nodiscard]] const char *toString(ToolChainKind kind) noexcept;

//===----------------------------------------------------------------------===//
// Toolchain platform
//===----------------------------------------------------------------------===//

enum class ToolChainPlatform : std::uint8_t {
  Invalid = 0,
  Windows,
  Linux,
  Darwin,
  FreeBSD,
  Unknown
};

[[nodiscard]] const char *toString(ToolChainPlatform platform) noexcept;

//===----------------------------------------------------------------------===//
// Tool kind
//===----------------------------------------------------------------------===//

enum class ToolKind : std::uint8_t {
  Invalid = 0,
  Frontend,
  LLVMBackend,
  Assembler,
  Linker,
  Archiver,
  Interpreter,
  Custom
};

[[nodiscard]] const char *toString(ToolKind kind) noexcept;

//===----------------------------------------------------------------------===//
// Tool path record
//===----------------------------------------------------------------------===//

class ToolPath final {
public:
  ToolPath() = default;

  explicit ToolPath(ToolKind kind) noexcept
      : Kind_(kind) {}

  ToolPath(ToolKind kind,
           basic::StringRef path)
      : Kind_(kind),
        Path_(path.str()) {}

  [[nodiscard]] ToolKind getKind() const noexcept {
    return Kind_;
  }

  void setKind(ToolKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] basic::StringRef getPath() const noexcept {
    return basic::StringRef(Path_);
  }

  void setPath(basic::StringRef path) {
    Path_ = path.str();
  }

  [[nodiscard]] bool hasPath() const noexcept {
    return !Path_.empty();
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Kind_ != ToolKind::Invalid && !Path_.empty();
  }

private:
  ToolKind Kind_ = ToolKind::Invalid;
  std::string Path_;
};

//===----------------------------------------------------------------------===//
// Toolchain result
//===----------------------------------------------------------------------===//

class ToolChainResult final {
public:
  ToolChainResult() = default;

  explicit ToolChainResult(bool success) noexcept
      : Success_(success) {}

  [[nodiscard]] bool succeeded() const noexcept {
    return Success_;
  }

  [[nodiscard]] bool failed() const noexcept {
    return !Success_;
  }

  void setSuccess(bool value) noexcept {
    Success_ = value;
  }

  [[nodiscard]] basic::StringRef getMessage() const noexcept {
    return basic::StringRef(Message_);
  }

  void setMessage(basic::StringRef message) {
    Message_ = message.str();
  }

  [[nodiscard]] bool hasMessage() const noexcept {
    return !Message_.empty();
  }

  [[nodiscard]] std::int32_t getExitCode() const noexcept {
    return ExitCode_;
  }

  void setExitCode(std::int32_t code) noexcept {
    ExitCode_ = code;
  }

  void clear() noexcept {
    Success_ = false;
    Message_.clear();
    ExitCode_ = 0;
  }

private:
  bool Success_ = false;
  std::string Message_;
  std::int32_t ExitCode_ = 0;
};

//===----------------------------------------------------------------------===//
// Toolchain
//===----------------------------------------------------------------------===//

class ToolChain {
public:
  explicit ToolChain(basic::DiagnosticEngine &diagnostics) noexcept
      : Diagnostics_(diagnostics) {}

  ToolChain(const ToolChain &) = delete;
  ToolChain &operator=(const ToolChain &) = delete;

  ToolChain(ToolChain &&) = delete;
  ToolChain &operator=(ToolChain &&) = delete;

  virtual ~ToolChain() = default;

  //===--------------------------------------------------------------------===//
  // Core accessors
  //===--------------------------------------------------------------------===//

  [[nodiscard]] basic::DiagnosticEngine &getDiagnostics() noexcept {
    return Diagnostics_;
  }

  [[nodiscard]] const basic::DiagnosticEngine &getDiagnostics() const noexcept {
    return Diagnostics_;
  }

  [[nodiscard]] ToolChainKind getKind() const noexcept {
    return Kind_;
  }

  void setKind(ToolChainKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] bool hasValidKind() const noexcept {
    return Kind_ != ToolChainKind::Invalid;
  }

  [[nodiscard]] ToolChainPlatform getPlatform() const noexcept {
    return Platform_;
  }

  void setPlatform(ToolChainPlatform platform) noexcept {
    Platform_ = platform;
  }

  [[nodiscard]] bool hasValidPlatform() const noexcept {
    return Platform_ != ToolChainPlatform::Invalid;
  }

  [[nodiscard]] basic::StringRef getName() const noexcept {
    return basic::StringRef(Name_);
  }

  void setName(basic::StringRef name) {
    Name_ = name.str();
  }

  [[nodiscard]] bool hasName() const noexcept {
    return !Name_.empty();
  }

  //===--------------------------------------------------------------------===//
  // Target / sysroot metadata
  //===--------------------------------------------------------------------===//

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

  //===--------------------------------------------------------------------===//
  // Tool lookup / storage
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const std::vector<ToolPath> &getToolPaths() const noexcept {
    return ToolPaths_;
  }

  [[nodiscard]] std::vector<ToolPath> &getToolPaths() noexcept {
    return ToolPaths_;
  }

  void addToolPath(const ToolPath &toolPath) {
    ToolPaths_.push_back(toolPath);
  }

  void addToolPath(ToolPath &&toolPath) {
    ToolPaths_.push_back(std::move(toolPath));
  }

  void addToolPath(ToolKind kind, basic::StringRef path) {
    ToolPaths_.emplace_back(kind, path);
  }

  void clearToolPaths() noexcept {
    ToolPaths_.clear();
  }

  [[nodiscard]] std::size_t getToolPathCount() const noexcept {
    return ToolPaths_.size();
  }

  [[nodiscard]] bool hasToolPaths() const noexcept {
    return !ToolPaths_.empty();
  }

  [[nodiscard]] const ToolPath *findToolPath(ToolKind kind) const noexcept {
    for (const ToolPath &toolPath : ToolPaths_) {
      if (toolPath.getKind() == kind) {
        return &toolPath;
      }
    }
    return nullptr;
  }

  [[nodiscard]] ToolPath *findToolPath(ToolKind kind) noexcept {
    for (ToolPath &toolPath : ToolPaths_) {
      if (toolPath.getKind() == kind) {
        return &toolPath;
      }
    }
    return nullptr;
  }

  [[nodiscard]] basic::StringRef getToolPath(ToolKind kind) const noexcept {
    const ToolPath *toolPath = findToolPath(kind);
    if (toolPath == nullptr) {
      return basic::StringRef();
    }
    return toolPath->getPath();
  }

  [[nodiscard]] bool hasTool(ToolKind kind) const noexcept {
    const ToolPath *toolPath = findToolPath(kind);
    return toolPath != nullptr && toolPath->hasPath();
  }

  //===--------------------------------------------------------------------===//
  // Search paths
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const std::vector<std::string> &getProgramSearchPaths() const
      noexcept {
    return ProgramSearchPaths_;
  }

  [[nodiscard]] std::vector<std::string> &getProgramSearchPaths() noexcept {
    return ProgramSearchPaths_;
  }

  void addProgramSearchPath(basic::StringRef path) {
    ProgramSearchPaths_.push_back(path.str());
  }

  void clearProgramSearchPaths() noexcept {
    ProgramSearchPaths_.clear();
  }

  [[nodiscard]] const std::vector<std::string> &getLibrarySearchPaths() const
      noexcept {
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

  [[nodiscard]] const std::vector<std::string> &getIncludeSearchPaths() const
      noexcept {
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

  //===--------------------------------------------------------------------===//
  // Configuration / execution
  //===--------------------------------------------------------------------===//

  [[nodiscard]] virtual bool configure(const DriverOptions &options) {
    OptionsSnapshot_ = options;
    if (options.hasTargetTriple()) {
      setTargetTriple(options.getTargetTriple());
    }
    if (options.hasSysRoot()) {
      setSysRoot(options.getSysRoot());
    }
    return true;
  }

  [[nodiscard]] virtual bool validateJob(const Job &job) const {
    return job.isValid();
  }

  [[nodiscard]] virtual ToolKind classifyToolForJob(
      const Job &job) const noexcept {
    switch (job.getKind()) {
    case JobKind::Frontend:
      return ToolKind::Frontend;
    case JobKind::Backend:
      return ToolKind::LLVMBackend;
    case JobKind::Assemble:
      return ToolKind::Assembler;
    case JobKind::Link:
      return ToolKind::Linker;
    case JobKind::Interpret:
      return ToolKind::Interpreter;
    case JobKind::Copy:
    case JobKind::Remove:
    case JobKind::Custom:
      return ToolKind::Custom;
    case JobKind::Invalid:
    default:
      return ToolKind::Invalid;
    }
  }

  [[nodiscard]] virtual ToolChainResult executeJob(const Job &job);

  //===--------------------------------------------------------------------===//
  // Option snapshot / results
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const DriverOptions &getOptionsSnapshot() const noexcept {
    return OptionsSnapshot_;
  }

  [[nodiscard]] DriverOptions &getOptionsSnapshot() noexcept {
    return OptionsSnapshot_;
  }

  [[nodiscard]] const ToolChainResult &getLastResult() const noexcept {
    return LastResult_;
  }

  [[nodiscard]] ToolChainResult &getLastResult() noexcept {
    return LastResult_;
  }

  [[nodiscard]] bool hadError() const noexcept {
    return HadError_;
  }

  void setHadError(bool value) noexcept {
    HadError_ = value;
  }

  [[nodiscard]] bool empty() const noexcept {
    return Name_.empty() &&
           TargetTriple_.empty() &&
           SysRoot_.empty() &&
           ToolPaths_.empty() &&
           ProgramSearchPaths_.empty() &&
           LibrarySearchPaths_.empty() &&
           IncludeSearchPaths_.empty();
  }

  virtual void clear() noexcept {
    Name_.clear();
    Kind_ = ToolChainKind::Generic;
    Platform_ = ToolChainPlatform::Unknown;
    TargetTriple_.clear();
    SysRoot_.clear();
    ToolPaths_.clear();
    ProgramSearchPaths_.clear();
    LibrarySearchPaths_.clear();
    IncludeSearchPaths_.clear();
    OptionsSnapshot_.clear();
    LastResult_.clear();
    HadError_ = false;
  }

  //===--------------------------------------------------------------------===//
  // Diagnostics helpers
  //===--------------------------------------------------------------------===//

  void diagnoseError(const char *message);
  void diagnoseError(basic::StringRef message);

protected:
  [[nodiscard]] ToolChainResult makeFailureResult(
      basic::StringRef message,
      std::int32_t exitCode = 1) const;

  [[nodiscard]] ToolChainResult makeSuccessResult(
      basic::StringRef message = {},
      std::int32_t exitCode = 0) const;

private:
  basic::DiagnosticEngine &Diagnostics_;
  std::string Name_;
  ToolChainKind Kind_ = ToolChainKind::Generic;
  ToolChainPlatform Platform_ = ToolChainPlatform::Unknown;

  std::string TargetTriple_;
  std::string SysRoot_;

  std::vector<ToolPath> ToolPaths_;
  std::vector<std::string> ProgramSearchPaths_;
  std::vector<std::string> LibrarySearchPaths_;
  std::vector<std::string> IncludeSearchPaths_;

  DriverOptions OptionsSnapshot_;
  ToolChainResult LastResult_;
  bool HadError_ = false;
};

} // namespace driver
} // namespace veyra

#endif // VEYRA_DRIVER_TOOLCHAIN_H