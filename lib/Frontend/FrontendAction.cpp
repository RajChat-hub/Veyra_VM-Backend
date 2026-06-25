  
//===--- FrontendAction.cpp - Veyra Frontend Actions -----------------------===//
//
// This file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Deterministic frontend action execution layer for the Veyra compiler
// toolchain.
//
// Design notes:
// - avoids C++20 requires-expressions so it builds cleanly on conservative
// toolchains such as MinGW/GCC setups commonly used in this project
// - uses direct FrontendContext method calls
// - preserves stable action-result reporting semantics
// - keeps begin/end invocation hooks available for future pipeline wiring
//
//===----------------------------------------------------------------------===//

#include "veyra/Frontend/FrontendAction.h"

#include "veyra/Frontend/FrontendContext.h"

#include <memory>
#include <utility>

namespace veyra {
namespace frontend {

//===----------------------------------------------------------------------===//
// FrontendAction
//===----------------------------------------------------------------------===//

bool FrontendAction::beginInvocation(FrontendContext& context) {
(void)context;
return true;
}

bool FrontendAction::endInvocation(FrontendContext& context) {
(void)context;
return true;
}

FrontendActionResult FrontendAction::run(FrontendContext& context) {
FrontendActionResult result;

if (!beginInvocation(context)) {
result.setSuccess(false);
result.setMessage("failed to begin frontend action invocation");
setLastResult(result);
return result;
}

if (!execute(context)) {
result.setSuccess(false);

if (getLastResult().hasMessage()) {
result.setMessage(getLastResult().getMessage());
} else {
result.setMessage("frontend action execution failed");
}

(void)endInvocation(context);
setLastResult(result);
return result;
}

if (!endInvocation(context)) {
result.setSuccess(false);
result.setMessage("failed to finalize frontend action invocation");
setLastResult(result);
return result;
}

result.setSuccess(true);
if (getLastResult().hasMessage()) {
result.setMessage(getLastResult().getMessage());
}

setLastResult(result);
return result;
}

//===----------------------------------------------------------------------===//
// ParseAction
//===----------------------------------------------------------------------===//

bool ParseAction::execute(FrontendContext& context) {
FrontendActionResult result;

const bool success = context.runParse();

result.setSuccess(success);
result.setMessage(success ? "parse completed" : "parse failed");
setLastResult(std::move(result));
return success;
}

//===----------------------------------------------------------------------===//
// SemaAction
//===----------------------------------------------------------------------===//

bool SemaAction::execute(FrontendContext& context) {
FrontendActionResult result;

const bool success = context.runSema();

result.setSuccess(success);
result.setMessage(success ? "semantic analysis completed"
: "semantic analysis failed");
setLastResult(std::move(result));
return success;
}

//===----------------------------------------------------------------------===//
// EmitVIRAction
//===----------------------------------------------------------------------===//

bool EmitVIRAction::execute(FrontendContext& context) {
FrontendActionResult result;

const bool success = context.runEmitVIR();

result.setSuccess(success);
result.setMessage(success ? "VIR emission completed" : "VIR emission failed");
setLastResult(std::move(result));
return success;
}

//===----------------------------------------------------------------------===//
// EmitLLVMAction
//===----------------------------------------------------------------------===//

bool EmitLLVMAction::execute(FrontendContext& context) {
FrontendActionResult result;

const bool success = context.runEmitLLVM();

result.setSuccess(success);
result.setMessage(success ? "LLVM IR emission completed"
: "LLVM IR emission failed");
setLastResult(std::move(result));
return success;
}

//===----------------------------------------------------------------------===//
// EmitObjectAction
//===----------------------------------------------------------------------===//

bool EmitObjectAction::execute(FrontendContext& context) {
FrontendActionResult result;

const bool success = context.runEmitObject();

result.setSuccess(success);
result.setMessage(success ? "object emission completed"
: "object emission failed");
setLastResult(std::move(result));
return success;
}

//===----------------------------------------------------------------------===//
// EmitAssemblyAction
//===----------------------------------------------------------------------===//

bool EmitAssemblyAction::execute(FrontendContext& context) {
FrontendActionResult result;

const bool success = context.runEmitAssembly();

result.setSuccess(success);
result.setMessage(success ? "assembly emission completed"
: "assembly emission failed");
setLastResult(std::move(result));
return success;
}

//===----------------------------------------------------------------------===//
// EmitExecutableAction
//===----------------------------------------------------------------------===//

bool EmitExecutableAction::execute(FrontendContext& context) {
FrontendActionResult result;

const bool success = context.runEmitExecutable();

result.setSuccess(success);
result.setMessage(success ? "executable emission completed"
: "executable emission failed");
setLastResult(std::move(result));
return success;
}

//===----------------------------------------------------------------------===//
// DumpASTAction
//===----------------------------------------------------------------------===//

bool DumpASTAction::execute(FrontendContext& context) {
FrontendActionResult result;

const bool success = context.runDumpAST();

result.setSuccess(success);
result.setMessage(success ? "AST dump completed" : "AST dump failed");
setLastResult(std::move(result));
return success;
}

//===----------------------------------------------------------------------===//
// DumpTokensAction
//===----------------------------------------------------------------------===//

bool DumpTokensAction::execute(FrontendContext& context) {
FrontendActionResult result;

const bool success = context.runDumpTokens();

result.setSuccess(success);
result.setMessage(success ? "token dump completed" : "token dump failed");
setLastResult(std::move(result));
return success;
}

//===----------------------------------------------------------------------===//
// PrintDiagnosticsOnlyAction
//===----------------------------------------------------------------------===//

bool PrintDiagnosticsOnlyAction::execute(FrontendContext& context) {
FrontendActionResult result;

const bool success = context.runPrintDiagnosticsOnly();

result.setSuccess(success);
result.setMessage(success ? "diagnostics printed"
: "failed to print diagnostics");
setLastResult(std::move(result));
return success;
}

//===----------------------------------------------------------------------===//
// Factory
//===----------------------------------------------------------------------===//

std::unique_ptr<FrontendAction> createFrontendAction(
FrontendActionKind kind) {
switch (kind) {
case FrontendActionKind::Parse:
return std::make_unique<ParseAction>();

case FrontendActionKind::Sema:
return std::make_unique<SemaAction>();

case FrontendActionKind::EmitVIR:
return std::make_unique<EmitVIRAction>();

case FrontendActionKind::EmitLLVM:
return std::make_unique<EmitLLVMAction>();

case FrontendActionKind::EmitObject:
return std::make_unique<EmitObjectAction>();

case FrontendActionKind::EmitAssembly:
return std::make_unique<EmitAssemblyAction>();

case FrontendActionKind::EmitExecutable:
return std::make_unique<EmitExecutableAction>();

case FrontendActionKind::DumpAST:
return std::make_unique<DumpASTAction>();

case FrontendActionKind::DumpTokens:
return std::make_unique<DumpTokensAction>();

case FrontendActionKind::PrintDiagnosticsOnly:
return std::make_unique<PrintDiagnosticsOnlyAction>();

case FrontendActionKind::Invalid:
default:
break;
}

return nullptr;
}

} // namespace frontend
} // namespace veyra