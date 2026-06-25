//===--- FrontendPipeline.h - Veyra Frontend Pipeline ----------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public frontend-pipeline declarations for the Veyra compiler toolchain.
// This subsystem defines the stable frontend pipeline driver used to execute
// one compiler invocation through parsing, semantic analysis, VIR emission,
// dumps, and later backend-oriented stages in a deterministic,
// diagnostics-friendly manner.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_FRONTEND_FRONTENDPIPELINE_H
#define VEYRA_FRONTEND_FRONTENDPIPELINE_H

#include "veyra/Basic/StringRef.h"
#include "veyra/Frontend/CompilerInvocation.h"
#include "veyra/Frontend/FrontendAction.h"
#include "veyra/Frontend/FrontendContext.h"
#include "veyra/Frontend/FrontendOptions.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace veyra {
namespace frontend {

//===----------------------------------------------------------------------===//
// Pipeline stage kind
//===----------------------------------------------------------------------===//

enum class FrontendStageKind : std::uint8_t {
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

[[nodiscard]] const char *toString(FrontendStageKind kind) noexcept;

//===----------------------------------------------------------------------===//
// Pipeline stage record
//===----------------------------------------------------------------------===//

class FrontendStageRecord final {
public:
  FrontendStageRecord() = default;

  explicit FrontendStageRecord(FrontendStageKind kind) noexcept
      : Kind_(kind) {}

  FrontendStageRecord(FrontendStageKind kind,
                      basic::StringRef name)
      : Kind_(kind),
        Name_(name.str()) {}

  [[nodiscard]] FrontendStageKind getKind() const noexcept {
    return Kind_;
  }

  void setKind(FrontendStageKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] basic::StringRef getName() const noexcept {
    return basic::StringRef(Name_);
  }

  void setName(basic::StringRef name) {
    Name_ = name.str();
  }

  [[nodiscard]] bool succeeded() const noexcept {
    return Succeeded_;
  }

  void setSucceeded(bool value) noexcept {
    Succeeded_ = value;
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

  [[nodiscard]] bool isValid() const noexcept {
    return Kind_ != FrontendStageKind::Invalid;
  }

  void clear() noexcept {
    Kind_ = FrontendStageKind::Invalid;
    Name_.clear();
    Succeeded_ = false;
    Message_.clear();
  }

private:
  FrontendStageKind Kind_ = FrontendStageKind::Invalid;
  std::string Name_;
  bool Succeeded_ = false;
  std::string Message_;
};

//===----------------------------------------------------------------------===//
// Pipeline result
//===----------------------------------------------------------------------===//

class FrontendPipelineResult final {
public:
  FrontendPipelineResult() = default;

  explicit FrontendPipelineResult(bool success) noexcept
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

  [[nodiscard]] const std::vector<FrontendStageRecord> &getStages() const noexcept {
    return Stages_;
  }

  [[nodiscard]] std::vector<FrontendStageRecord> &getStages() noexcept {
    return Stages_;
  }

  void addStage(const FrontendStageRecord &stage) {
    Stages_.push_back(stage);
  }

  void addStage(FrontendStageRecord &&stage) {
    Stages_.push_back(std::move(stage));
  }

  [[nodiscard]] std::size_t getStageCount() const noexcept {
    return Stages_.size();
  }

  [[nodiscard]] bool hasStages() const noexcept {
    return !Stages_.empty();
  }

  [[nodiscard]] const FrontendStageRecord *getStage(std::size_t index) const noexcept {
    if (index >= Stages_.size()) {
      return nullptr;
    }
    return &Stages_[index];
  }

  [[nodiscard]] FrontendStageRecord *getStage(std::size_t index) noexcept {
    if (index >= Stages_.size()) {
      return nullptr;
    }
    return &Stages_[index];
  }

  void clear() noexcept {
    Success_ = false;
    Message_.clear();
    Stages_.clear();
  }

private:
  bool Success_ = false;
  std::string Message_;
  std::vector<FrontendStageRecord> Stages_;
};

//===----------------------------------------------------------------------===//
// Frontend pipeline
//===----------------------------------------------------------------------===//

class FrontendPipeline final {
public:
  FrontendPipeline() = default;

  explicit FrontendPipeline(FrontendContext *context) noexcept
      : Context_(context) {}

  FrontendPipeline(const FrontendPipeline &) = delete;
  FrontendPipeline &operator=(const FrontendPipeline &) = delete;

  FrontendPipeline(FrontendPipeline &&) = delete;
  FrontendPipeline &operator=(FrontendPipeline &&) = delete;

  ~FrontendPipeline() = default;

  //===--------------------------------------------------------------------===//
  // Context / invocation access
  //===--------------------------------------------------------------------===//

  [[nodiscard]] FrontendContext *getContext() noexcept {
    return Context_;
  }

  [[nodiscard]] const FrontendContext *getContext() const noexcept {
    return Context_;
  }

  void setContext(FrontendContext *context) noexcept {
    Context_ = context;
  }

  [[nodiscard]] bool hasContext() const noexcept {
    return Context_ != nullptr;
  }

  [[nodiscard]] const CompilerInvocation *getInvocation() const noexcept {
    if (Context_ == nullptr) {
      return nullptr;
    }
    return &Context_->getInvocation();
  }

  [[nodiscard]] const FrontendOptions *getOptions() const noexcept {
    if (Context_ == nullptr) {
      return nullptr;
    }
    return &Context_->getOptions();
  }

  //===--------------------------------------------------------------------===//
  // Pipeline execution
  //===--------------------------------------------------------------------===//

  [[nodiscard]] FrontendPipelineResult run();
  [[nodiscard]] FrontendPipelineResult runAction(FrontendAction &action);

  [[nodiscard]] FrontendPipelineResult runParse();
  [[nodiscard]] FrontendPipelineResult runSema();
  [[nodiscard]] FrontendPipelineResult runEmitVIR();
  [[nodiscard]] FrontendPipelineResult runEmitLLVM();
  [[nodiscard]] FrontendPipelineResult runEmitObject();
  [[nodiscard]] FrontendPipelineResult runEmitAssembly();
  [[nodiscard]] FrontendPipelineResult runEmitExecutable();
  [[nodiscard]] FrontendPipelineResult runDumpAST();
  [[nodiscard]] FrontendPipelineResult runDumpTokens();
  [[nodiscard]] FrontendPipelineResult runPrintDiagnosticsOnly();

  //===--------------------------------------------------------------------===//
  // Stage planning helpers
  //===--------------------------------------------------------------------===//

  [[nodiscard]] std::vector<FrontendStageKind> buildStagePlan() const;
  [[nodiscard]] static FrontendStageKind
  actionKindToStageKind(FrontendActionKind kind) noexcept;

  //===--------------------------------------------------------------------===//
  // Action factory helpers
  //===--------------------------------------------------------------------===//

  [[nodiscard]] std::unique_ptr<FrontendAction>
  createActionForInvocation() const;

  [[nodiscard]] std::unique_ptr<FrontendAction>
  createActionForStage(FrontendStageKind kind) const;

  //===--------------------------------------------------------------------===//
  // Last result access
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const FrontendPipelineResult &getLastResult() const noexcept {
    return LastResult_;
  }

  [[nodiscard]] FrontendPipelineResult &getLastResult() noexcept {
    return LastResult_;
  }

  void clear() noexcept {
    LastResult_.clear();
  }

private:
  [[nodiscard]] FrontendPipelineResult
  runSingleStage(FrontendStageKind kind,
                 bool (FrontendContext::*stageFn)(),
                 basic::StringRef stageName);

  [[nodiscard]] FrontendPipelineResult
  makeFailureResult(basic::StringRef message) const;

private:
  FrontendContext *Context_ = nullptr;
  FrontendPipelineResult LastResult_;
};

} // namespace frontend
} // namespace veyra

#endif // VEYRA_FRONTEND_FRONTENDPIPELINE_H