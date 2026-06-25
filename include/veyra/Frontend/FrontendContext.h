//===--- FrontendContext.h - Veyra Frontend Execution Context --------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public frontend-context declarations for the Veyra compiler toolchain.
// This subsystem defines the stable frontend execution context used to hold
// one compilation session's invocation, options, source manager, AST context,
// parsed module, semantic state, VIR state, diagnostics, and stage helpers in
// a deterministic, diagnostics-friendly form.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_FRONTEND_FRONTENDCONTEXT_H
#define VEYRA_FRONTEND_FRONTENDCONTEXT_H

#include "veyra/AST/ASTContext.h"
#include "veyra/AST/Module.h"
#include "veyra/Basic/Diagnostics.h"
#include "veyra/Basic/SourceManager.h"
#include "veyra/Frontend/CompilerInvocation.h"
#include "veyra/Frontend/FrontendOptions.h"
#include "veyra/Sema/Sema.h"
#include "veyra/VIR/LowerToVIR.h"
#include "veyra/VIR/VIRModule.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

namespace veyra {
namespace frontend {

class FrontendContext final {
public:
  FrontendContext(basic::DiagnosticEngine &diagnostics,
                  basic::SourceManager &sourceManager) noexcept
      : Diagnostics_(diagnostics),
        SourceManager_(sourceManager),
        ASTContext_(sourceManager),
        Sema_(ASTContext_, diagnostics),
        LowerToVIR_(ASTContext_, Sema_, diagnostics) {}

  FrontendContext(const CompilerInvocation &invocation,
                  basic::DiagnosticEngine &diagnostics,
                  basic::SourceManager &sourceManager) noexcept
      : Invocation_(invocation),
        Diagnostics_(diagnostics),
        SourceManager_(sourceManager),
        ASTContext_(sourceManager),
        Sema_(ASTContext_, diagnostics),
        LowerToVIR_(ASTContext_, Sema_, diagnostics) {
    Options_.applyInvocation(Invocation_);
  }

  FrontendContext(const FrontendContext &) = delete;
  FrontendContext &operator=(const FrontendContext &) = delete;

  FrontendContext(FrontendContext &&) = delete;
  FrontendContext &operator=(FrontendContext &&) = delete;

  ~FrontendContext() = default;

  //===--------------------------------------------------------------------===//
  // Core state access
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const CompilerInvocation &getInvocation() const noexcept {
    return Invocation_;
  }

  [[nodiscard]] CompilerInvocation &getInvocation() noexcept {
    return Invocation_;
  }

  void setInvocation(const CompilerInvocation &invocation) {
    Invocation_ = invocation;
    Options_.applyInvocation(Invocation_);
  }

  void setInvocation(CompilerInvocation &&invocation) {
    Invocation_ = std::move(invocation);
    Options_.applyInvocation(Invocation_);
  }

  [[nodiscard]] const FrontendOptions &getOptions() const noexcept {
    return Options_;
  }

  [[nodiscard]] FrontendOptions &getOptions() noexcept {
    return Options_;
  }

  void setOptions(const FrontendOptions &options) {
    Options_ = options;
  }

  void setOptions(FrontendOptions &&options) {
    Options_ = std::move(options);
  }

  [[nodiscard]] basic::DiagnosticEngine &getDiagnostics() noexcept {
    return Diagnostics_;
  }

  [[nodiscard]] const basic::DiagnosticEngine &getDiagnostics() const noexcept {
    return Diagnostics_;
  }

  [[nodiscard]] basic::SourceManager &getSourceManager() noexcept {
    return SourceManager_;
  }

  [[nodiscard]] const basic::SourceManager &getSourceManager() const noexcept {
    return SourceManager_;
  }

  [[nodiscard]] ast::ASTContext &getASTContext() noexcept {
    return ASTContext_;
  }

  [[nodiscard]] const ast::ASTContext &getASTContext() const noexcept {
    return ASTContext_;
  }

  [[nodiscard]] sema::Sema &getSema() noexcept {
    return Sema_;
  }

  [[nodiscard]] const sema::Sema &getSema() const noexcept {
    return Sema_;
  }

  [[nodiscard]] vir::LowerToVIR &getLowerToVIR() noexcept {
    return LowerToVIR_;
  }

  [[nodiscard]] const vir::LowerToVIR &getLowerToVIR() const noexcept {
    return LowerToVIR_;
  }

  //===--------------------------------------------------------------------===//
  // Parsed / lowered artifacts
  //===--------------------------------------------------------------------===//

  [[nodiscard]] ast::Module *getParsedModule() noexcept {
    return ParsedModule_.get();
  }

  [[nodiscard]] const ast::Module *getParsedModule() const noexcept {
    return ParsedModule_.get();
  }

  void setParsedModule(std::unique_ptr<ast::Module> module) {
    ParsedModule_ = std::move(module);
  }

  [[nodiscard]] std::unique_ptr<ast::Module> takeParsedModule() noexcept {
    return std::move(ParsedModule_);
  }

  [[nodiscard]] bool hasParsedModule() const noexcept {
    return ParsedModule_ != nullptr;
  }

  [[nodiscard]] vir::VIRModule *getVIRModule() noexcept {
    return VIRModule_.get();
  }

  [[nodiscard]] const vir::VIRModule *getVIRModule() const noexcept {
    return VIRModule_.get();
  }

  void setVIRModule(std::unique_ptr<vir::VIRModule> module) {
    VIRModule_ = std::move(module);
  }

  [[nodiscard]] std::unique_ptr<vir::VIRModule> takeVIRModule() noexcept {
    return std::move(VIRModule_);
  }

  [[nodiscard]] bool hasVIRModule() const noexcept {
    return VIRModule_ != nullptr;
  }

  //===--------------------------------------------------------------------===//
  // Current input tracking
  //===--------------------------------------------------------------------===//

  [[nodiscard]] std::size_t getCurrentInputIndex() const noexcept {
    return CurrentInputIndex_;
  }

  void setCurrentInputIndex(std::size_t index) noexcept {
    CurrentInputIndex_ = index;
  }

  [[nodiscard]] bool hasCurrentInput() const noexcept {
    return Invocation_.getInput(CurrentInputIndex_) != nullptr;
  }

  [[nodiscard]] const InputFile *getCurrentInputFile() const noexcept {
    return Invocation_.getInput(CurrentInputIndex_);
  }

  [[nodiscard]] InputFile *getCurrentInputFile() noexcept {
    return Invocation_.getInput(CurrentInputIndex_);
  }

  [[nodiscard]] basic::StringRef getCurrentInputPath() const noexcept {
    const InputFile *input = getCurrentInputFile();
    if (input == nullptr) {
      return basic::StringRef();
    }
    return input->getPath();
  }

  //===--------------------------------------------------------------------===//
  // Stage execution helpers
  //===--------------------------------------------------------------------===//

  [[nodiscard]] bool runParse();
  [[nodiscard]] bool runSema();
  [[nodiscard]] bool runEmitVIR();

  [[nodiscard]] bool runLLVMGen() {
    LastStageMessage_ = "LLVM generation not implemented yet";
    return false;
  }

  [[nodiscard]] bool runCodeGen() {
    LastStageMessage_ = "code generation not implemented yet";
    return false;
  }

  [[nodiscard]] bool runEmitLLVM() {
    return runLLVMGen();
  }

  [[nodiscard]] bool runEmitObject() {
    return runCodeGen();
  }

  [[nodiscard]] bool runEmitAssembly() {
    return runCodeGen();
  }

  [[nodiscard]] bool runEmitExecutable() {
    return runCodeGen();
  }

  [[nodiscard]] bool runDumpAST();
  [[nodiscard]] bool runDumpTokens();

  [[nodiscard]] bool runPrintDiagnosticsOnly() {
    LastStageMessage_.clear();
    return true;
  }

  [[nodiscard]] bool printDiagnostics() {
    LastStageMessage_.clear();
    return true;
  }

  //===--------------------------------------------------------------------===//
  // Stage result state
  //===--------------------------------------------------------------------===//

  [[nodiscard]] bool parseCompleted() const noexcept {
    return ParseCompleted_;
  }

  void setParseCompleted(bool value) noexcept {
    ParseCompleted_ = value;
  }

  [[nodiscard]] bool semaCompleted() const noexcept {
    return SemaCompleted_;
  }

  void setSemaCompleted(bool value) noexcept {
    SemaCompleted_ = value;
  }

  [[nodiscard]] bool virCompleted() const noexcept {
    return VIRCompleted_;
  }

  void setVIRCompleted(bool value) noexcept {
    VIRCompleted_ = value;
  }

  [[nodiscard]] bool hadError() const noexcept {
    return HadError_;
  }

  void setHadError(bool value) noexcept {
    HadError_ = value;
  }

  [[nodiscard]] basic::StringRef getLastStageMessage() const noexcept {
    return basic::StringRef(LastStageMessage_);
  }

  void setLastStageMessage(basic::StringRef message) {
    LastStageMessage_ = message.str();
  }

  //===--------------------------------------------------------------------===//
  // Reset / maintenance
  //===--------------------------------------------------------------------===//

  void clear() noexcept {
    ParsedModule_.reset();
    VIRModule_.reset();
    CurrentInputIndex_ = 0;
    ParseCompleted_ = false;
    SemaCompleted_ = false;
    VIRCompleted_ = false;
    HadError_ = false;
    LastStageMessage_.clear();
  }

private:
  CompilerInvocation Invocation_;
  FrontendOptions Options_;

  basic::DiagnosticEngine &Diagnostics_;
  basic::SourceManager &SourceManager_;
  ast::ASTContext ASTContext_;
  sema::Sema Sema_;
  vir::LowerToVIR LowerToVIR_;

  std::unique_ptr<ast::Module> ParsedModule_;
  std::unique_ptr<vir::VIRModule> VIRModule_;

  std::size_t CurrentInputIndex_ = 0;
  bool ParseCompleted_ = false;
  bool SemaCompleted_ = false;
  bool VIRCompleted_ = false;
  bool HadError_ = false;
  std::string LastStageMessage_;
};

} // namespace frontend
} // namespace veyra

#endif // VEYRA_FRONTEND_FRONTENDCONTEXT_H