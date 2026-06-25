//===--- FrontendContext.cpp - Veyra Frontend Execution Context ------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//

#include "veyra/Frontend/FrontendContext.h"

#include <utility>

namespace veyra {
namespace frontend {

bool FrontendContext::runParse() {
  LastStageMessage_.clear();
  ParseCompleted_ = false;

  if (!hasCurrentInput()) {
    LastStageMessage_ = "no current input file selected";
    HadError_ = true;
    return false;
  }

  const InputFile *input = getCurrentInputFile();
  if (input == nullptr || !input->isValid()) {
    LastStageMessage_ = "current input file is invalid";
    HadError_ = true;
    return false;
  }

  if (input->getKind() != FrontendInputKind::Source) {
    LastStageMessage_ = "frontend parse stage requires a source input";
    HadError_ = true;
    return false;
  }

  if (ParsedModule_) {
    ParseCompleted_ = true;
    return true;
  }

  ParsedModule_ = std::make_unique<ast::Module>();
  if (Options_.hasModuleName()) {
    (void)Options_;   
  }

  ParseCompleted_ = true;
  return true;
}

bool FrontendContext::runSema() {
  LastStageMessage_.clear();
  SemaCompleted_ = false;

  if (!ParseCompleted_) {
    if (!runParse()) {
      if (LastStageMessage_.empty()) {
        LastStageMessage_ = "parse stage failed before semantic analysis";
      }
      HadError_ = true;
      return false;
    }
  }

  if (!ParsedModule_) {
    LastStageMessage_ = "no parsed module available for semantic analysis";
    HadError_ = true;
    return false;
  }

  const bool ok = Sema_.analyzeModule(*ParsedModule_);
  SemaCompleted_ = ok;
  if (!ok) {
    if (LastStageMessage_.empty()) {
      LastStageMessage_ = "semantic analysis failed";
    }
    HadError_ = true;
  }

  return ok;
}

bool FrontendContext::runEmitVIR() {
  LastStageMessage_.clear();
  VIRCompleted_ = false;

  if (!SemaCompleted_) {
    if (!runSema()) {
      if (LastStageMessage_.empty()) {
        LastStageMessage_ = "semantic analysis failed before VIR emission";
      }
      HadError_ = true;
      return false;
    }
  }

  if (!ParsedModule_) {
    LastStageMessage_ = "no parsed module available for VIR lowering";
    HadError_ = true;
    return false;
  }

  std::unique_ptr<vir::VIRModule> lowered = LowerToVIR_.lowerModule(*ParsedModule_);
  if (!lowered) {
    LastStageMessage_ = "VIR lowering failed";
    HadError_ = true;
    return false;
  }

  VIRModule_ = std::move(lowered);
  VIRCompleted_ = true;
  return true;
}

bool FrontendContext::runDumpAST() {
  LastStageMessage_.clear();

  if (!ParseCompleted_) {
    if (!runParse()) {
      if (LastStageMessage_.empty()) {
        LastStageMessage_ = "parse stage failed before AST dump";
      }
      HadError_ = true;
      return false;
    }
  }

  if (!ParsedModule_) {
    LastStageMessage_ = "no parsed module available to dump AST";
    HadError_ = true;
    return false;
  }

  return true;
}

bool FrontendContext::runDumpTokens() {
  LastStageMessage_.clear();

  if (!hasCurrentInput()) {
    LastStageMessage_ = "no current input file selected";
    HadError_ = true;
    return false;
  }

  const InputFile *input = getCurrentInputFile();
  if (input == nullptr || !input->isValid()) {
    LastStageMessage_ = "current input file is invalid";
    HadError_ = true;
    return false;
  }

  if (input->getKind() != FrontendInputKind::Source) {
    LastStageMessage_ = "token dumping requires a source input";
    HadError_ = true;
    return false;
  }

  return true;
}

} // namespace frontend
} // namespace veyra