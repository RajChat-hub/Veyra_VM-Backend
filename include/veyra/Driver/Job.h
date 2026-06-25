//===--- Job.h - Veyra Compilation Job Descriptions ------------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public job declarations for the Veyra compiler toolchain.
// This subsystem defines stable compilation-job structures used by the driver
// to represent frontend, backend, assembler, linker, and utility execution
// nodes in a deterministic, diagnostics-friendly form.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_DRIVER_JOB_H
#define VEYRA_DRIVER_JOB_H

#include "veyra/Basic/StringRef.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace veyra {
namespace driver {

//===----------------------------------------------------------------------===//
// Job kind
//===----------------------------------------------------------------------===//

enum class JobKind : std::uint8_t {
  Invalid = 0,
  Frontend,
  Backend,
  Assemble,
  Link,
  Interpret,
  Copy,
  Remove,
  Custom
};

[[nodiscard]] const char *toString(JobKind kind) noexcept;

//===----------------------------------------------------------------------===//
// Job state
//===----------------------------------------------------------------------===//

enum class JobState : std::uint8_t {
  Invalid = 0,
  Created,
  Queued,
  Running,
  Finished,
  Failed,
  Skipped
};

[[nodiscard]] const char *toString(JobState state) noexcept;

//===----------------------------------------------------------------------===//
// Job action kind
//===----------------------------------------------------------------------===//

enum class JobActionKind : std::uint8_t {
  Invalid = 0,
  Parse,
  Sema,
  EmitVIR,
  EmitLLVM,
  EmitAssembly,
  EmitObject,
  EmitExecutable,
  Assemble,
  Link,
  Interpret,
  Custom
};

[[nodiscard]] const char *toString(JobActionKind kind) noexcept;

//===----------------------------------------------------------------------===//
// Job result
//===----------------------------------------------------------------------===//

class JobResult final {
public:
  JobResult() = default;

  explicit JobResult(bool success) noexcept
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
// Job input
//===----------------------------------------------------------------------===//

class JobInput final {
public:
  JobInput() = default;

  explicit JobInput(basic::StringRef path)
      : Path_(path.str()) {}

  JobInput(basic::StringRef path,
           bool temporary) noexcept
      : Path_(path.str()),
        Temporary_(temporary) {}

  [[nodiscard]] basic::StringRef getPath() const noexcept {
    return basic::StringRef(Path_);
  }

  void setPath(basic::StringRef path) {
    Path_ = path.str();
  }

  [[nodiscard]] bool isTemporary() const noexcept {
    return Temporary_;
  }

  void setTemporary(bool value) noexcept {
    Temporary_ = value;
  }

  [[nodiscard]] bool hasPath() const noexcept {
    return !Path_.empty();
  }

  [[nodiscard]] bool isValid() const noexcept {
    return !Path_.empty();
  }

private:
  std::string Path_;
  bool Temporary_ = false;
};

//===----------------------------------------------------------------------===//
// Job output
//===----------------------------------------------------------------------===//

class JobOutput final {
public:
  JobOutput() = default;

  explicit JobOutput(basic::StringRef path)
      : Path_(path.str()) {}

  JobOutput(basic::StringRef path,
            bool temporary) noexcept
      : Path_(path.str()),
        Temporary_(temporary) {}

  [[nodiscard]] basic::StringRef getPath() const noexcept {
    return basic::StringRef(Path_);
  }

  void setPath(basic::StringRef path) {
    Path_ = path.str();
  }

  [[nodiscard]] bool isTemporary() const noexcept {
    return Temporary_;
  }

  void setTemporary(bool value) noexcept {
    Temporary_ = value;
  }

  [[nodiscard]] bool hasPath() const noexcept {
    return !Path_.empty();
  }

  [[nodiscard]] bool isValid() const noexcept {
    return !Path_.empty();
  }

private:
  std::string Path_;
  bool Temporary_ = false;
};

//===----------------------------------------------------------------------===//
// Job
//===----------------------------------------------------------------------===//

class Job final {
public:
  Job() = default;

  explicit Job(JobKind kind) noexcept
      : Kind_(kind) {}

  Job(JobKind kind,
      JobActionKind actionKind) noexcept
      : Kind_(kind),
        ActionKind_(actionKind) {}

  Job(const Job &) = delete;
  Job &operator=(const Job &) = delete;

  Job(Job &&) noexcept = default;
  Job &operator=(Job &&) noexcept = default;

  ~Job() = default;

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

  [[nodiscard]] JobKind getKind() const noexcept {
    return Kind_;
  }

  void setKind(JobKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] bool hasValidKind() const noexcept {
    return Kind_ != JobKind::Invalid;
  }

  [[nodiscard]] JobActionKind getActionKind() const noexcept {
    return ActionKind_;
  }

  void setActionKind(JobActionKind kind) noexcept {
    ActionKind_ = kind;
  }

  [[nodiscard]] bool hasValidActionKind() const noexcept {
    return ActionKind_ != JobActionKind::Invalid;
  }

  [[nodiscard]] JobState getState() const noexcept {
    return State_;
  }

  void setState(JobState state) noexcept {
    State_ = state;
  }

  [[nodiscard]] bool isFinished() const noexcept {
    return State_ == JobState::Finished;
  }

  [[nodiscard]] bool isRunning() const noexcept {
    return State_ == JobState::Running;
  }

  [[nodiscard]] bool isFailed() const noexcept {
    return State_ == JobState::Failed;
  }

  //===--------------------------------------------------------------------===//
  // Executable / command metadata
  //===--------------------------------------------------------------------===//

  [[nodiscard]] basic::StringRef getExecutablePath() const noexcept {
    return basic::StringRef(ExecutablePath_);
  }

  void setExecutablePath(basic::StringRef path) {
    ExecutablePath_ = path.str();
  }

  [[nodiscard]] bool hasExecutablePath() const noexcept {
    return !ExecutablePath_.empty();
  }

  [[nodiscard]] const std::vector<std::string> &getArguments() const noexcept {
    return Arguments_;
  }

  [[nodiscard]] std::vector<std::string> &getArguments() noexcept {
    return Arguments_;
  }

  void addArgument(basic::StringRef arg) {
    Arguments_.push_back(arg.str());
  }

  void clearArguments() noexcept {
    Arguments_.clear();
  }

  [[nodiscard]] std::size_t getArgumentCount() const noexcept {
    return Arguments_.size();
  }

  [[nodiscard]] bool hasArguments() const noexcept {
    return !Arguments_.empty();
  }

  [[nodiscard]] const std::string *getArgument(std::size_t index) const noexcept {
    if (index >= Arguments_.size()) {
      return nullptr;
    }
    return &Arguments_[index];
  }

  [[nodiscard]] std::string *getArgument(std::size_t index) noexcept {
    if (index >= Arguments_.size()) {
      return nullptr;
    }
    return &Arguments_[index];
  }

  //===--------------------------------------------------------------------===//
  // Inputs
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const std::vector<JobInput> &getInputs() const noexcept {
    return Inputs_;
  }

  [[nodiscard]] std::vector<JobInput> &getInputs() noexcept {
    return Inputs_;
  }

  void addInput(const JobInput &input) {
    Inputs_.push_back(input);
  }

  void addInput(JobInput &&input) {
    Inputs_.push_back(std::move(input));
  }

  void addInput(basic::StringRef path, bool temporary = false) {
    Inputs_.emplace_back(path, temporary);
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

  [[nodiscard]] const JobInput *getInput(std::size_t index) const noexcept {
    if (index >= Inputs_.size()) {
      return nullptr;
    }
    return &Inputs_[index];
  }

  [[nodiscard]] JobInput *getInput(std::size_t index) noexcept {
    if (index >= Inputs_.size()) {
      return nullptr;
    }
    return &Inputs_[index];
  }

  //===--------------------------------------------------------------------===//
  // Outputs
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const std::vector<JobOutput> &getOutputs() const noexcept {
    return Outputs_;
  }

  [[nodiscard]] std::vector<JobOutput> &getOutputs() noexcept {
    return Outputs_;
  }

  void addOutput(const JobOutput &output) {
    Outputs_.push_back(output);
  }

  void addOutput(JobOutput &&output) {
    Outputs_.push_back(std::move(output));
  }

  void addOutput(basic::StringRef path, bool temporary = false) {
    Outputs_.emplace_back(path, temporary);
  }

  void clearOutputs() noexcept {
    Outputs_.clear();
  }

  [[nodiscard]] std::size_t getOutputCount() const noexcept {
    return Outputs_.size();
  }

  [[nodiscard]] bool hasOutputs() const noexcept {
    return !Outputs_.empty();
  }

  [[nodiscard]] const JobOutput *getOutput(std::size_t index) const noexcept {
    if (index >= Outputs_.size()) {
      return nullptr;
    }
    return &Outputs_[index];
  }

  [[nodiscard]] JobOutput *getOutput(std::size_t index) noexcept {
    if (index >= Outputs_.size()) {
      return nullptr;
    }
    return &Outputs_[index];
  }

  [[nodiscard]] basic::StringRef getPrimaryOutputPath() const noexcept {
    if (Outputs_.empty()) {
      return basic::StringRef();
    }
    return Outputs_.front().getPath();
  }

  //===--------------------------------------------------------------------===//
  // Dependency edges
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const std::vector<std::size_t> &getDependencies() const noexcept {
    return Dependencies_;
  }

  [[nodiscard]] std::vector<std::size_t> &getDependencies() noexcept {
    return Dependencies_;
  }

  void addDependency(std::size_t index) {
    Dependencies_.push_back(index);
  }

  void clearDependencies() noexcept {
    Dependencies_.clear();
  }

  [[nodiscard]] std::size_t getDependencyCount() const noexcept {
    return Dependencies_.size();
  }

  [[nodiscard]] bool hasDependencies() const noexcept {
    return !Dependencies_.empty();
  }

  //===--------------------------------------------------------------------===//
  // Result / status
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const JobResult &getLastResult() const noexcept {
    return LastResult_;
  }

  [[nodiscard]] JobResult &getLastResult() noexcept {
    return LastResult_;
  }

  void setLastResult(const JobResult &result) {
    LastResult_ = result;
  }

  void setLastResult(JobResult &&result) {
    LastResult_ = std::move(result);
  }

  [[nodiscard]] bool hadError() const noexcept {
    return HadError_;
  }

  void setHadError(bool value) noexcept {
    HadError_ = value;
  }

  [[nodiscard]] bool empty() const noexcept {
    return Name_.empty() &&
           ExecutablePath_.empty() &&
           Inputs_.empty() &&
           Outputs_.empty() &&
           Arguments_.empty();
  }

  [[nodiscard]] bool isValid() const noexcept {
    return hasValidKind() && hasValidActionKind();
  }

  void clear() noexcept {
    Name_.clear();
    Kind_ = JobKind::Invalid;
    ActionKind_ = JobActionKind::Invalid;
    State_ = JobState::Created;
    ExecutablePath_.clear();
    Arguments_.clear();
    Inputs_.clear();
    Outputs_.clear();
    Dependencies_.clear();
    LastResult_.clear();
    HadError_ = false;
  }

private:
  std::string Name_;
  JobKind Kind_ = JobKind::Invalid;
  JobActionKind ActionKind_ = JobActionKind::Invalid;
  JobState State_ = JobState::Created;

  std::string ExecutablePath_;
  std::vector<std::string> Arguments_;
  std::vector<JobInput> Inputs_;
  std::vector<JobOutput> Outputs_;
  std::vector<std::size_t> Dependencies_;

  JobResult LastResult_;
  bool HadError_ = false;
};

} // namespace driver
} // namespace veyra

#endif // VEYRA_DRIVER_JOB_H