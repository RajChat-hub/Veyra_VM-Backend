//===--- Compilation.h - Veyra Compilation Graph ---------------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public compilation declarations for the Veyra compiler toolchain.
// This subsystem defines the stable compilation object used by the driver to
// collect jobs, track inputs and outputs, preserve driver/frontend/backend
// configuration, and represent one deterministic compilation session.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_DRIVER_COMPILATION_H
#define VEYRA_DRIVER_COMPILATION_H

#include "veyra/Basic/StringRef.h"
#include "veyra/Driver/DriverOptions.h"
#include "veyra/Driver/Job.h"
#include "veyra/Driver/OutputFileMap.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace veyra {
namespace driver {

//===----------------------------------------------------------------------===//
// Compilation kind
//===----------------------------------------------------------------------===//

enum class CompilationKind : std::uint8_t {
  Invalid = 0,
  Full,
  FrontendOnly,
  BackendOnly,
  LinkOnly
};

[[nodiscard]] const char *toString(CompilationKind kind) noexcept;

//===----------------------------------------------------------------------===//
// Compilation state
//===----------------------------------------------------------------------===//

enum class CompilationState : std::uint8_t {
  Invalid = 0,
  Created,
  Planned,
  Running,
  Finished,
  Failed
};

[[nodiscard]] const char *toString(CompilationState state) noexcept;

//===----------------------------------------------------------------------===//
// Compilation result
//===----------------------------------------------------------------------===//

class CompilationResult final {
public:
  CompilationResult() = default;

  explicit CompilationResult(bool success) noexcept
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

  void clear() noexcept {
    Success_ = false;
    Message_.clear();
  }

private:
  bool Success_ = false;
  std::string Message_;
};

//===----------------------------------------------------------------------===//
// Compilation
//===----------------------------------------------------------------------===//

class Compilation final {
public:
  Compilation() = default;

  explicit Compilation(const DriverOptions &options)
      : Options_(options) {}

  Compilation(const Compilation &) = delete;
  Compilation &operator=(const Compilation &) = delete;

  Compilation(Compilation &&) noexcept = default;
  Compilation &operator=(Compilation &&) noexcept = default;

  ~Compilation() = default;

  //===--------------------------------------------------------------------===//
  // Core metadata
  //===--------------------------------------------------------------------===//

  [[nodiscard]] basic::StringRef getName() const noexcept {
    return basic::StringRef(Name_);
  }

  void setName(basic::StringRef name) {
    Name_ = name.str();
  }

  [[nodiscard]] bool hasName() const noexcept {
    return !Name_.empty();
  }

  [[nodiscard]] CompilationKind getKind() const noexcept {
    return Kind_;
  }

  void setKind(CompilationKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] bool hasValidKind() const noexcept {
    return Kind_ != CompilationKind::Invalid;
  }

  [[nodiscard]] CompilationState getState() const noexcept {
    return State_;
  }

  void setState(CompilationState state) noexcept {
    State_ = state;
  }

  [[nodiscard]] bool isFinished() const noexcept {
    return State_ == CompilationState::Finished;
  }

  [[nodiscard]] bool isRunning() const noexcept {
    return State_ == CompilationState::Running;
  }

  [[nodiscard]] bool isFailed() const noexcept {
    return State_ == CompilationState::Failed;
  }

  //===--------------------------------------------------------------------===//
  // Driver options / output map
  //===--------------------------------------------------------------------===//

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
  // Input files
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const std::vector<std::string> &getInputs() const noexcept {
    return Inputs_;
  }

  [[nodiscard]] std::vector<std::string> &getInputs() noexcept {
    return Inputs_;
  }

  void addInput(basic::StringRef inputPath) {
    Inputs_.push_back(inputPath.str());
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

  [[nodiscard]] const std::string *getInput(std::size_t index) const noexcept {
    if (index >= Inputs_.size()) {
      return nullptr;
    }
    return &Inputs_[index];
  }

  [[nodiscard]] std::string *getInput(std::size_t index) noexcept {
    if (index >= Inputs_.size()) {
      return nullptr;
    }
    return &Inputs_[index];
  }

  //===--------------------------------------------------------------------===//
  // Final output tracking
  //===--------------------------------------------------------------------===//

  [[nodiscard]] basic::StringRef getPrimaryOutputPath() const noexcept {
    return basic::StringRef(PrimaryOutputPath_);
  }

  void setPrimaryOutputPath(basic::StringRef path) {
    PrimaryOutputPath_ = path.str();
  }

  [[nodiscard]] bool hasPrimaryOutputPath() const noexcept {
    return !PrimaryOutputPath_.empty();
  }

  [[nodiscard]] const std::vector<std::string> &getProducedOutputs() const noexcept {
    return ProducedOutputs_;
  }

  [[nodiscard]] std::vector<std::string> &getProducedOutputs() noexcept {
    return ProducedOutputs_;
  }

  void addProducedOutput(basic::StringRef outputPath) {
    ProducedOutputs_.push_back(outputPath.str());
  }

  void clearProducedOutputs() noexcept {
    ProducedOutputs_.clear();
  }

  [[nodiscard]] std::size_t getProducedOutputCount() const noexcept {
    return ProducedOutputs_.size();
  }

  [[nodiscard]] bool hasProducedOutputs() const noexcept {
    return !ProducedOutputs_.empty();
  }

  //===--------------------------------------------------------------------===//
  // Job graph
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const std::vector<std::unique_ptr<Job>> &getJobs() const noexcept {
    return Jobs_;
  }

  [[nodiscard]] std::vector<std::unique_ptr<Job>> &getJobs() noexcept {
    return Jobs_;
  }

  void addJob(std::unique_ptr<Job> job) {
    if (job) {
      Jobs_.push_back(std::move(job));
    }
  }

  [[nodiscard]] std::size_t getJobCount() const noexcept {
    return Jobs_.size();
  }

  [[nodiscard]] bool hasJobs() const noexcept {
    return !Jobs_.empty();
  }

  [[nodiscard]] const Job *getJob(std::size_t index) const noexcept {
    if (index >= Jobs_.size()) {
      return nullptr;
    }
    return Jobs_[index].get();
  }

  [[nodiscard]] Job *getJob(std::size_t index) noexcept {
    if (index >= Jobs_.size()) {
      return nullptr;
    }
    return Jobs_[index].get();
  }

  void clearJobs() noexcept {
    Jobs_.clear();
  }

  //===--------------------------------------------------------------------===//
  // Dependency / argument snapshots
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const std::vector<std::string> &getCommandLine() const noexcept {
    return CommandLine_;
  }

  [[nodiscard]] std::vector<std::string> &getCommandLine() noexcept {
    return CommandLine_;
  }

  void addCommandLineArg(basic::StringRef arg) {
    CommandLine_.push_back(arg.str());
  }

  void clearCommandLine() noexcept {
    CommandLine_.clear();
  }

  [[nodiscard]] std::size_t getCommandLineArgCount() const noexcept {
    return CommandLine_.size();
  }

  [[nodiscard]] bool hasCommandLine() const noexcept {
    return !CommandLine_.empty();
  }

  //===--------------------------------------------------------------------===//
  // Execution / status
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const CompilationResult &getLastResult() const noexcept {
    return LastResult_;
  }

  [[nodiscard]] CompilationResult &getLastResult() noexcept {
    return LastResult_;
  }

  void setLastResult(const CompilationResult &result) {
    LastResult_ = result;
  }

  void setLastResult(CompilationResult &&result) {
    LastResult_ = std::move(result);
  }

  [[nodiscard]] bool hadError() const noexcept {
    return HadError_;
  }

  void setHadError(bool value) noexcept {
    HadError_ = value;
  }

  [[nodiscard]] bool empty() const noexcept {
    return Inputs_.empty() &&
           Jobs_.empty() &&
           ProducedOutputs_.empty() &&
           PrimaryOutputPath_.empty();
  }

  [[nodiscard]] bool isValid() const noexcept {
    return hasValidKind() && hasInputs();
  }

  void clear() noexcept {
    Name_.clear();
    Kind_ = CompilationKind::Full;
    State_ = CompilationState::Created;
    Options_.clear();
    OutputFileMap_.clear();
    Inputs_.clear();
    PrimaryOutputPath_.clear();
    ProducedOutputs_.clear();
    Jobs_.clear();
    CommandLine_.clear();
    LastResult_.clear();
    HadError_ = false;
  }

private:
  std::string Name_;
  CompilationKind Kind_ = CompilationKind::Full;
  CompilationState State_ = CompilationState::Created;

  DriverOptions Options_;
  OutputFileMap OutputFileMap_;

  std::vector<std::string> Inputs_;
  std::string PrimaryOutputPath_;
  std::vector<std::string> ProducedOutputs_;

  std::vector<std::unique_ptr<Job>> Jobs_;
  std::vector<std::string> CommandLine_;

  CompilationResult LastResult_;
  bool HadError_ = false;
};

} // namespace driver
} // namespace veyra

#endif // VEYRA_DRIVER_COMPILATION_H