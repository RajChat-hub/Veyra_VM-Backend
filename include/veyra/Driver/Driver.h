//===--- Driver.h - Veyra Compilation Driver -------------------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public driver declarations for the Veyra compiler toolchain.
// This subsystem defines the stable top-level compilation driver used to
// transform command-line intent into compilations, jobs, toolchain decisions,
// frontend/backend execution, and final outputs in a deterministic,
// diagnostics-friendly form.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_DRIVER_DRIVER_H
#define VEYRA_DRIVER_DRIVER_H

#include "veyra/Basic/Diagnostics.h"
#include "veyra/Basic/StringRef.h"
#include "veyra/Driver/Compilation.h"
#include "veyra/Driver/DriverOptions.h"
#include "veyra/Driver/OutputFileMap.h"
#include "veyra/Driver/ToolChain.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace veyra {
namespace driver {

//===----------------------------------------------------------------------===//
// Driver mode
//===----------------------------------------------------------------------===//

enum class DriverMode : std::uint8_t {
  Invalid = 0,
  Compile,
  Interpret,
  PrintVersion,
  PrintHelp
};

[[nodiscard]] const char *toString(DriverMode mode) noexcept;

//===----------------------------------------------------------------------===//
// Driver phase
//===----------------------------------------------------------------------===//

enum class DriverPhase : std::uint8_t {
  Invalid = 0,
  ParseOptions,
  BuildCompilation,
  SelectToolChain,
  ExecuteCompilation,
  Finished
};

[[nodiscard]] const char *toString(DriverPhase phase) noexcept;

//===----------------------------------------------------------------------===//
// Driver result
//===----------------------------------------------------------------------===//

class DriverResult final {
public:
  DriverResult() = default;

  explicit DriverResult(bool success) noexcept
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

  [[nodiscard]] DriverPhase getFailedPhase() const noexcept {
    return FailedPhase_;
  }

  void setFailedPhase(DriverPhase phase) noexcept {
    FailedPhase_ = phase;
  }

  [[nodiscard]] bool hasFailedPhase() const noexcept {
    return FailedPhase_ != DriverPhase::Invalid;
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

  void clear() noexcept {
    Success_ = false;
    FailedPhase_ = DriverPhase::Invalid;
    Message_.clear();
  }

private:
  bool Success_ = false;
  DriverPhase FailedPhase_ = DriverPhase::Invalid;
  std::string Message_;
};

//===----------------------------------------------------------------------===//
// Driver
//===----------------------------------------------------------------------===//

class Driver final {
public:
  explicit Driver(basic::DiagnosticEngine &diagnostics);

  Driver(const Driver &) = delete;
  Driver &operator=(const Driver &) = delete;

  Driver(Driver &&) = delete;
  Driver &operator=(Driver &&) = delete;

  ~Driver() = default;

  //===--------------------------------------------------------------------===//
  // Core accessors
  //===--------------------------------------------------------------------===//

  [[nodiscard]] basic::DiagnosticEngine &getDiagnostics() noexcept {
    return Diagnostics_;
  }

  [[nodiscard]] const basic::DiagnosticEngine &getDiagnostics() const noexcept {
    return Diagnostics_;
  }

  [[nodiscard]] const DriverOptions &getOptions() const noexcept {
    return Options_;
  }

  [[nodiscard]] DriverOptions &getOptions() noexcept {
    return Options_;
  }

  void setOptions(const DriverOptions &options) {
    Options_ = options;
  }

  void setOptions(DriverOptions &&options) {
    Options_ = std::move(options);
  }

  [[nodiscard]] DriverMode getMode() const noexcept {
    return Mode_;
  }

  void setMode(DriverMode mode) noexcept {
    Mode_ = mode;
  }

  [[nodiscard]] bool hasValidMode() const noexcept {
    return Mode_ != DriverMode::Invalid;
  }

  [[nodiscard]] DriverPhase getCurrentPhase() const noexcept {
    return CurrentPhase_;
  }

  void setCurrentPhase(DriverPhase phase) noexcept {
    CurrentPhase_ = phase;
  }

  //===--------------------------------------------------------------------===//
  // Compilation / toolchain state
  //===--------------------------------------------------------------------===//

  [[nodiscard]] Compilation *getCompilation() noexcept {
    return Compilation_.get();
  }

  [[nodiscard]] const Compilation *getCompilation() const noexcept {
    return Compilation_.get();
  }

  void setCompilation(std::unique_ptr<Compilation> compilation) {
    Compilation_ = std::move(compilation);
  }

  [[nodiscard]] std::unique_ptr<Compilation> takeCompilation() noexcept {
    return std::move(Compilation_);
  }

  [[nodiscard]] bool hasCompilation() const noexcept {
    return Compilation_ != nullptr;
  }

  void clearCompilation() noexcept {
    Compilation_.reset();
  }

  [[nodiscard]] ToolChain *getToolChain() noexcept {
    return ToolChain_.get();
  }

  [[nodiscard]] const ToolChain *getToolChain() const noexcept {
    return ToolChain_.get();
  }

  void setToolChain(std::unique_ptr<ToolChain> toolChain) {
    ToolChain_ = std::move(toolChain);
  }

  [[nodiscard]] std::unique_ptr<ToolChain> takeToolChain() noexcept {
    return std::move(ToolChain_);
  }

  [[nodiscard]] bool hasToolChain() const noexcept {
    return ToolChain_ != nullptr;
  }

  void clearToolChain() noexcept {
    ToolChain_.reset();
  }

  [[nodiscard]] const OutputFileMap &getOutputFileMap() const noexcept {
    return OutputFileMap_;
  }

  [[nodiscard]] OutputFileMap &getOutputFileMap() noexcept {
    return OutputFileMap_;
  }

  void setOutputFileMap(const OutputFileMap &map) {
    OutputFileMap_ = map;
  }

  void setOutputFileMap(OutputFileMap &&map) {
    OutputFileMap_ = std::move(map);
  }

  //===--------------------------------------------------------------------===//
  // Command-line argument storage
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const std::vector<std::string> &getArgs() const noexcept {
    return Args_;
  }

  [[nodiscard]] std::vector<std::string> &getArgs() noexcept {
    return Args_;
  }

  void setArgs(const std::vector<std::string> &args) {
    Args_ = args;
  }

  void setArgs(std::vector<std::string> &&args) {
    Args_ = std::move(args);
  }

  void addArg(basic::StringRef arg) {
    Args_.push_back(arg.str());
  }

  void clearArgs() noexcept {
    Args_.clear();
  }

  [[nodiscard]] std::size_t getArgCount() const noexcept {
    return Args_.size();
  }

  [[nodiscard]] bool hasArgs() const noexcept {
    return !Args_.empty();
  }

  //===--------------------------------------------------------------------===//
  // Driver entry points
  //===--------------------------------------------------------------------===//

  [[nodiscard]] DriverResult run(int argc, const char *const *argv);
  [[nodiscard]] DriverResult run(const std::vector<std::string> &args);

  [[nodiscard]] bool parseDriverOptions(int argc, const char *const *argv);
  [[nodiscard]] bool parseDriverOptions(const std::vector<std::string> &args);

  [[nodiscard]] bool buildCompilation();
  [[nodiscard]] bool selectToolChain();
  [[nodiscard]] bool executeCompilation();

  //===--------------------------------------------------------------------===//
  // Helpers
  //===--------------------------------------------------------------------===//

  [[nodiscard]] std::unique_ptr<Compilation> createCompilation() const;
  [[nodiscard]] std::unique_ptr<ToolChain> createToolChain() const;

  [[nodiscard]] bool buildOutputFileMap();
  [[nodiscard]] bool validateOptions() const;

  //===--------------------------------------------------------------------===//
  // Result / status
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const DriverResult &getLastResult() const noexcept {
    return LastResult_;
  }

  [[nodiscard]] DriverResult &getLastResult() noexcept {
    return LastResult_;
  }

  [[nodiscard]] bool hadError() const noexcept {
    return HadError_;
  }

  void setHadError(bool value) noexcept {
    HadError_ = value;
  }

  void clear() noexcept {
    Options_.clear();
    Mode_ = DriverMode::Compile;
    CurrentPhase_ = DriverPhase::Invalid;
    Compilation_.reset();
    ToolChain_.reset();
    OutputFileMap_.clear();
    Args_.clear();
    LastResult_.clear();
    HadError_ = false;
  }

  //===--------------------------------------------------------------------===//
  // Diagnostics helpers
  //===--------------------------------------------------------------------===//

  void diagnoseError(const char *message);
  void diagnoseError(basic::StringRef message);

private:
  [[nodiscard]] DriverResult makeFailureResult(DriverPhase phase,
                                               basic::StringRef message);
  [[nodiscard]] DriverResult makeSuccessResult(basic::StringRef message);

private:
  basic::DiagnosticEngine &Diagnostics_;
  DriverOptions Options_;
  DriverMode Mode_ = DriverMode::Compile;
  DriverPhase CurrentPhase_ = DriverPhase::Invalid;

  std::unique_ptr<Compilation> Compilation_;
  std::unique_ptr<ToolChain> ToolChain_;
  OutputFileMap OutputFileMap_;
  std::vector<std::string> Args_;

  DriverResult LastResult_;
  bool HadError_ = false;
};

} // namespace driver
} // namespace veyra

#endif // VEYRA_DRIVER_DRIVER_H