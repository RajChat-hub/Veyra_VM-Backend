//===--- FrontendPipeline.cpp - Veyra Frontend Pipeline --------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//

#include "veyra/Frontend/FrontendPipeline.h"

#include <utility>

namespace veyra {
namespace frontend {

const char *toString(FrontendStageKind kind) noexcept {
  switch (kind) {
  case FrontendStageKind::Invalid:
    return "Invalid";
  case FrontendStageKind::Parse:
    return "Parse";
  case FrontendStageKind::Sema:
    return "Sema";
  case FrontendStageKind::EmitVIR:
    return "EmitVIR";
  case FrontendStageKind::EmitLLVM:
    return "EmitLLVM";
  case FrontendStageKind::EmitObject:
    return "EmitObject";
  case FrontendStageKind::EmitAssembly:
    return "EmitAssembly";
  case FrontendStageKind::EmitExecutable:
    return "EmitExecutable";
  case FrontendStageKind::DumpAST:
    return "DumpAST";
  case FrontendStageKind::DumpTokens:
    return "DumpTokens";
  case FrontendStageKind::PrintDiagnosticsOnly:
    return "PrintDiagnosticsOnly";
  default:
    return "Invalid";
  }
}

FrontendPipelineResult FrontendPipeline::makeFailureResult(
    basic::StringRef message) const {
  FrontendPipelineResult result(false);
  result.setMessage(message);
  return result;
}

FrontendStageKind
FrontendPipeline::actionKindToStageKind(FrontendActionKind kind) noexcept {
  switch (kind) {
  case FrontendActionKind::Parse:
    return FrontendStageKind::Parse;
  case FrontendActionKind::Sema:
    return FrontendStageKind::Sema;
  case FrontendActionKind::EmitVIR:
    return FrontendStageKind::EmitVIR;
  case FrontendActionKind::EmitLLVM:
    return FrontendStageKind::EmitLLVM;
  case FrontendActionKind::EmitObject:
    return FrontendStageKind::EmitObject;
  case FrontendActionKind::EmitAssembly:
    return FrontendStageKind::EmitAssembly;
  case FrontendActionKind::EmitExecutable:
    return FrontendStageKind::EmitExecutable;
  case FrontendActionKind::DumpAST:
    return FrontendStageKind::DumpAST;
  case FrontendActionKind::DumpTokens:
    return FrontendStageKind::DumpTokens;
  case FrontendActionKind::PrintDiagnosticsOnly:
    return FrontendStageKind::PrintDiagnosticsOnly;
  case FrontendActionKind::Invalid:
  default:
    return FrontendStageKind::Invalid;
  }
}

std::unique_ptr<FrontendAction>
FrontendPipeline::createActionForInvocation() const {
  if (Context_ == nullptr) {
    return nullptr;
  }

  return createFrontendAction(Context_->getInvocation().getActionKind());
}

std::unique_ptr<FrontendAction>
FrontendPipeline::createActionForStage(FrontendStageKind kind) const {
  switch (kind) {
  case FrontendStageKind::Parse:
    return createFrontendAction(FrontendActionKind::Parse);
  case FrontendStageKind::Sema:
    return createFrontendAction(FrontendActionKind::Sema);
  case FrontendStageKind::EmitVIR:
    return createFrontendAction(FrontendActionKind::EmitVIR);
  case FrontendStageKind::EmitLLVM:
    return createFrontendAction(FrontendActionKind::EmitLLVM);
  case FrontendStageKind::EmitObject:
    return createFrontendAction(FrontendActionKind::EmitObject);
  case FrontendStageKind::EmitAssembly:
    return createFrontendAction(FrontendActionKind::EmitAssembly);
  case FrontendStageKind::EmitExecutable:
    return createFrontendAction(FrontendActionKind::EmitExecutable);
  case FrontendStageKind::DumpAST:
    return createFrontendAction(FrontendActionKind::DumpAST);
  case FrontendStageKind::DumpTokens:
    return createFrontendAction(FrontendActionKind::DumpTokens);
  case FrontendStageKind::PrintDiagnosticsOnly:
    return createFrontendAction(FrontendActionKind::PrintDiagnosticsOnly);
  case FrontendStageKind::Invalid:
  default:
    return nullptr;
  }
}

std::vector<FrontendStageKind> FrontendPipeline::buildStagePlan() const {
  std::vector<FrontendStageKind> stages;

  if (Context_ == nullptr) {
    return stages;
  }

  const CompilerInvocation &invocation = Context_->getInvocation();
  const FrontendOptions &options = Context_->getOptions();
  const PipelineOptions &pipeline = options.getPipelineOptions();

  if (invocation.dumpTokens()) {
    stages.push_back(FrontendStageKind::DumpTokens);
    return stages;
  }

  if (invocation.dumpAST()) {
    stages.push_back(FrontendStageKind::Parse);
    stages.push_back(FrontendStageKind::DumpAST);
    return stages;
  }

  if (invocation.dumpVIR()) {
    stages.push_back(FrontendStageKind::Parse);
    stages.push_back(FrontendStageKind::Sema);
    stages.push_back(FrontendStageKind::EmitVIR);
    return stages;
  }

  switch (invocation.getActionKind()) {
  case FrontendActionKind::Parse:
    stages.push_back(FrontendStageKind::Parse);
    break;

  case FrontendActionKind::Sema:
    stages.push_back(FrontendStageKind::Parse);
    stages.push_back(FrontendStageKind::Sema);
    break;

  case FrontendActionKind::EmitVIR:
    stages.push_back(FrontendStageKind::Parse);
    stages.push_back(FrontendStageKind::Sema);
    stages.push_back(FrontendStageKind::EmitVIR);
    break;

  case FrontendActionKind::EmitLLVM:
    stages.push_back(FrontendStageKind::Parse);
    stages.push_back(FrontendStageKind::Sema);
    stages.push_back(FrontendStageKind::EmitVIR);
    stages.push_back(FrontendStageKind::EmitLLVM);
    break;

  case FrontendActionKind::EmitObject:
    stages.push_back(FrontendStageKind::Parse);
    stages.push_back(FrontendStageKind::Sema);
    stages.push_back(FrontendStageKind::EmitVIR);
    stages.push_back(FrontendStageKind::EmitObject);
    break;

  case FrontendActionKind::EmitAssembly:
    stages.push_back(FrontendStageKind::Parse);
    stages.push_back(FrontendStageKind::Sema);
    stages.push_back(FrontendStageKind::EmitVIR);
    stages.push_back(FrontendStageKind::EmitAssembly);
    break;

  case FrontendActionKind::EmitExecutable:
    stages.push_back(FrontendStageKind::Parse);
    stages.push_back(FrontendStageKind::Sema);
    stages.push_back(FrontendStageKind::EmitVIR);
    stages.push_back(FrontendStageKind::EmitExecutable);
    break;

  case FrontendActionKind::DumpAST:
    stages.push_back(FrontendStageKind::Parse);
    stages.push_back(FrontendStageKind::DumpAST);
    break;

  case FrontendActionKind::DumpTokens:
    stages.push_back(FrontendStageKind::DumpTokens);
    break;

  case FrontendActionKind::PrintDiagnosticsOnly:
    stages.push_back(FrontendStageKind::PrintDiagnosticsOnly);
    break;

  case FrontendActionKind::Invalid:
  default:
    break;
  }

  if (!pipeline.runParser()) {
    std::vector<FrontendStageKind> filtered;
    for (FrontendStageKind stage : stages) {
      if (stage != FrontendStageKind::Parse) {
        filtered.push_back(stage);
      }
    }
    stages = std::move(filtered);
  }

  if (!pipeline.runSema()) {
    std::vector<FrontendStageKind> filtered;
    for (FrontendStageKind stage : stages) {
      if (stage != FrontendStageKind::Sema) {
        filtered.push_back(stage);
      }
    }
    stages = std::move(filtered);
  }

  if (!pipeline.runVIRGen()) {
    std::vector<FrontendStageKind> filtered;
    for (FrontendStageKind stage : stages) {
      if (stage != FrontendStageKind::EmitVIR) {
        filtered.push_back(stage);
      }
    }
    stages = std::move(filtered);
  }

  if (!pipeline.runLLVMGen()) {
    std::vector<FrontendStageKind> filtered;
    for (FrontendStageKind stage : stages) {
      if (stage != FrontendStageKind::EmitLLVM) {
        filtered.push_back(stage);
      }
    }
    stages = std::move(filtered);
  }

  if (!pipeline.runCodeGen()) {
    std::vector<FrontendStageKind> filtered;
    for (FrontendStageKind stage : stages) {
      if (stage != FrontendStageKind::EmitObject &&
          stage != FrontendStageKind::EmitAssembly &&
          stage != FrontendStageKind::EmitExecutable) {
        filtered.push_back(stage);
      }
    }
    stages = std::move(filtered);
  }

  if (pipeline.syntaxOnly()) {
    std::vector<FrontendStageKind> filtered;
    for (FrontendStageKind stage : stages) {
      if (stage == FrontendStageKind::Parse ||
          stage == FrontendStageKind::DumpTokens ||
          stage == FrontendStageKind::DumpAST ||
          stage == FrontendStageKind::PrintDiagnosticsOnly) {
        filtered.push_back(stage);
      }
    }
    stages = std::move(filtered);
  }

  return stages;
}

FrontendPipelineResult
FrontendPipeline::runSingleStage(FrontendStageKind kind,
                                 bool (FrontendContext::*stageFn)(),
                                 basic::StringRef stageName) {
  if (Context_ == nullptr) {
    return makeFailureResult("frontend pipeline has no context");
  }

  FrontendPipelineResult result;
  FrontendStageRecord stage(kind, stageName);

  const bool ok = (Context_->*stageFn)();
  stage.setSucceeded(ok);
  stage.setMessage(Context_->getLastStageMessage());

  result.addStage(stage);
  result.setSuccess(ok);

  if (!ok) {
    if (stage.hasMessage()) {
      result.setMessage(stage.getMessage());
    } else {
      result.setMessage(stageName);
    }
  } else if (stage.hasMessage()) {
    result.setMessage(stage.getMessage());
  }

  LastResult_ = result;
  return result;
}

FrontendPipelineResult FrontendPipeline::runAction(FrontendAction &action) {
  if (Context_ == nullptr) {
    LastResult_ = makeFailureResult("frontend pipeline has no context");
    return LastResult_;
  }

  FrontendPipelineResult pipelineResult;
  FrontendActionResult actionResult = action.run(*Context_);

  FrontendStageRecord stage(actionKindToStageKind(action.getKind()),
                            action.getActionName());
  stage.setSucceeded(actionResult.succeeded());
  stage.setMessage(actionResult.getMessage());

  pipelineResult.addStage(stage);
  pipelineResult.setSuccess(actionResult.succeeded());

  if (actionResult.hasMessage()) {
    pipelineResult.setMessage(actionResult.getMessage());
  } else if (!actionResult.succeeded()) {
    pipelineResult.setMessage(action.getActionName());
  }

  LastResult_ = pipelineResult;
  return LastResult_;
}

FrontendPipelineResult FrontendPipeline::runParse() {
  return runSingleStage(FrontendStageKind::Parse,
                        &FrontendContext::runParse,
                        "Parse");
}

FrontendPipelineResult FrontendPipeline::runSema() {
  return runSingleStage(FrontendStageKind::Sema,
                        &FrontendContext::runSema,
                        "Sema");
}

FrontendPipelineResult FrontendPipeline::runEmitVIR() {
  return runSingleStage(FrontendStageKind::EmitVIR,
                        &FrontendContext::runEmitVIR,
                        "EmitVIR");
}

FrontendPipelineResult FrontendPipeline::runEmitLLVM() {
  return runSingleStage(FrontendStageKind::EmitLLVM,
                        &FrontendContext::runEmitLLVM,
                        "EmitLLVM");
}

FrontendPipelineResult FrontendPipeline::runEmitObject() {
  return runSingleStage(FrontendStageKind::EmitObject,
                        &FrontendContext::runEmitObject,
                        "EmitObject");
}

FrontendPipelineResult FrontendPipeline::runEmitAssembly() {
  return runSingleStage(FrontendStageKind::EmitAssembly,
                        &FrontendContext::runEmitAssembly,
                        "EmitAssembly");
}

FrontendPipelineResult FrontendPipeline::runEmitExecutable() {
  return runSingleStage(FrontendStageKind::EmitExecutable,
                        &FrontendContext::runEmitExecutable,
                        "EmitExecutable");
}

FrontendPipelineResult FrontendPipeline::runDumpAST() {
  return runSingleStage(FrontendStageKind::DumpAST,
                        &FrontendContext::runDumpAST,
                        "DumpAST");
}

FrontendPipelineResult FrontendPipeline::runDumpTokens() {
  return runSingleStage(FrontendStageKind::DumpTokens,
                        &FrontendContext::runDumpTokens,
                        "DumpTokens");
}

FrontendPipelineResult FrontendPipeline::runPrintDiagnosticsOnly() {
  return runSingleStage(FrontendStageKind::PrintDiagnosticsOnly,
                        &FrontendContext::runPrintDiagnosticsOnly,
                        "PrintDiagnosticsOnly");
}

FrontendPipelineResult FrontendPipeline::run() {
  LastResult_.clear();

  if (Context_ == nullptr) {
    LastResult_ = makeFailureResult("frontend pipeline has no context");
    return LastResult_;
  }

  if (!Context_->getInvocation().isValid()) {
    LastResult_ = makeFailureResult("compiler invocation is not valid");
    return LastResult_;
  }

  const std::vector<FrontendStageKind> plan = buildStagePlan();
  if (plan.empty()) {
    LastResult_ = makeFailureResult("no frontend stages selected");
    return LastResult_;
  }

  FrontendPipelineResult result(true);

  for (FrontendStageKind stageKind : plan) {
    FrontendPipelineResult stageResult;

    switch (stageKind) {
    case FrontendStageKind::Parse:
      stageResult = runParse();
      break;
    case FrontendStageKind::Sema:
      stageResult = runSema();
      break;
    case FrontendStageKind::EmitVIR:
      stageResult = runEmitVIR();
      break;
    case FrontendStageKind::EmitLLVM:
      stageResult = runEmitLLVM();
      break;
    case FrontendStageKind::EmitObject:
      stageResult = runEmitObject();
      break;
    case FrontendStageKind::EmitAssembly:
      stageResult = runEmitAssembly();
      break;
    case FrontendStageKind::EmitExecutable:
      stageResult = runEmitExecutable();
      break;
    case FrontendStageKind::DumpAST:
      stageResult = runDumpAST();
      break;
    case FrontendStageKind::DumpTokens:
      stageResult = runDumpTokens();
      break;
    case FrontendStageKind::PrintDiagnosticsOnly:
      stageResult = runPrintDiagnosticsOnly();
      break;
    case FrontendStageKind::Invalid:
    default:
      stageResult = makeFailureResult("invalid frontend stage");
      break;
    }

    for (const FrontendStageRecord &record : stageResult.getStages()) {
      result.addStage(record);
    }

    if (stageResult.failed()) {
      result.setSuccess(false);
      if (stageResult.hasMessage()) {
        result.setMessage(stageResult.getMessage());
      } else {
        result.setMessage(toString(stageKind));
      }
      LastResult_ = result;
      return LastResult_;
    }

    if (stageResult.hasMessage()) {
      result.setMessage(stageResult.getMessage());
    }
  }

  result.setSuccess(true);
  LastResult_ = result;
  return LastResult_;
}

} // namespace frontend
} // namespace veyra