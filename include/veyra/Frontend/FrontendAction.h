//===--- FrontendAction.h - Veyra Frontend Actions -------------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public frontend-action declarations for the Veyra compiler toolchain.
// This subsystem defines stable frontend-action interfaces used to execute
// compiler stages such as parsing, semantic analysis, VIR emission, AST/token
// dumping, and later backend-oriented actions in a deterministic,
// diagnostics-friendly manner.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_FRONTEND_FRONTENDACTION_H
#define VEYRA_FRONTEND_FRONTENDACTION_H

#include "veyra/AST/Module.h"
#include "veyra/Basic/Diagnostics.h"
#include "veyra/Basic/StringRef.h"
#include "veyra/Frontend/CompilerInvocation.h"

#include <cstddef>
#include <cstdint>
#include <memory>

namespace veyra {
namespace frontend {

class FrontendContext;

//===----------------------------------------------------------------------===//
// Frontend action result
//===----------------------------------------------------------------------===//

class FrontendActionResult final {
public:
  FrontendActionResult() = default;

  explicit FrontendActionResult(bool success) noexcept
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
// Frontend action base
//===----------------------------------------------------------------------===//

class FrontendAction {
public:
  FrontendAction() = default;

  FrontendAction(const FrontendAction &) = delete;
  FrontendAction &operator=(const FrontendAction &) = delete;

  FrontendAction(FrontendAction &&) = delete;
  FrontendAction &operator=(FrontendAction &&) = delete;

  virtual ~FrontendAction() = default;

  [[nodiscard]] virtual FrontendActionKind getKind() const noexcept = 0;

  [[nodiscard]] virtual const char *getActionName() const noexcept = 0;

  [[nodiscard]] virtual bool beginInvocation(FrontendContext &context);
  [[nodiscard]] virtual bool execute(FrontendContext &context) = 0;
  [[nodiscard]] virtual bool endInvocation(FrontendContext &context);

  [[nodiscard]] FrontendActionResult run(FrontendContext &context);

protected:
  void setLastResult(const FrontendActionResult &result) {
    LastResult_ = result;
  }

  void setLastResult(FrontendActionResult &&result) {
    LastResult_ = std::move(result);
  }

  [[nodiscard]] const FrontendActionResult &getLastResult() const noexcept {
    return LastResult_;
  }

  [[nodiscard]] FrontendActionResult &getLastResult() noexcept {
    return LastResult_;
  }

private:
  FrontendActionResult LastResult_;
};

//===----------------------------------------------------------------------===//
// Concrete frontend actions
//===----------------------------------------------------------------------===//

class ParseAction final : public FrontendAction {
public:
  ParseAction() = default;
  ~ParseAction() override = default;

  [[nodiscard]] FrontendActionKind getKind() const noexcept override {
    return FrontendActionKind::Parse;
  }

  [[nodiscard]] const char *getActionName() const noexcept override {
    return "ParseAction";
  }

  [[nodiscard]] bool execute(FrontendContext &context) override;
};

class SemaAction final : public FrontendAction {
public:
  SemaAction() = default;
  ~SemaAction() override = default;

  [[nodiscard]] FrontendActionKind getKind() const noexcept override {
    return FrontendActionKind::Sema;
  }

  [[nodiscard]] const char *getActionName() const noexcept override {
    return "SemaAction";
  }

  [[nodiscard]] bool execute(FrontendContext &context) override;
};

class EmitVIRAction final : public FrontendAction {
public:
  EmitVIRAction() = default;
  ~EmitVIRAction() override = default;

  [[nodiscard]] FrontendActionKind getKind() const noexcept override {
    return FrontendActionKind::EmitVIR;
  }

  [[nodiscard]] const char *getActionName() const noexcept override {
    return "EmitVIRAction";
  }

  [[nodiscard]] bool execute(FrontendContext &context) override;
};

class EmitLLVMAction final : public FrontendAction {
public:
  EmitLLVMAction() = default;
  ~EmitLLVMAction() override = default;

  [[nodiscard]] FrontendActionKind getKind() const noexcept override {
    return FrontendActionKind::EmitLLVM;
  }

  [[nodiscard]] const char *getActionName() const noexcept override {
    return "EmitLLVMAction";
  }

  [[nodiscard]] bool execute(FrontendContext &context) override;
};

class EmitObjectAction final : public FrontendAction {
public:
  EmitObjectAction() = default;
  ~EmitObjectAction() override = default;

  [[nodiscard]] FrontendActionKind getKind() const noexcept override {
    return FrontendActionKind::EmitObject;
  }

  [[nodiscard]] const char *getActionName() const noexcept override {
    return "EmitObjectAction";
  }

  [[nodiscard]] bool execute(FrontendContext &context) override;
};

class EmitAssemblyAction final : public FrontendAction {
public:
  EmitAssemblyAction() = default;
  ~EmitAssemblyAction() override = default;

  [[nodiscard]] FrontendActionKind getKind() const noexcept override {
    return FrontendActionKind::EmitAssembly;
  }

  [[nodiscard]] const char *getActionName() const noexcept override {
    return "EmitAssemblyAction";
  }

  [[nodiscard]] bool execute(FrontendContext &context) override;
};

class EmitExecutableAction final : public FrontendAction {
public:
  EmitExecutableAction() = default;
  ~EmitExecutableAction() override = default;

  [[nodiscard]] FrontendActionKind getKind() const noexcept override {
    return FrontendActionKind::EmitExecutable;
  }

  [[nodiscard]] const char *getActionName() const noexcept override {
    return "EmitExecutableAction";
  }

  [[nodiscard]] bool execute(FrontendContext &context) override;
};

class DumpASTAction final : public FrontendAction {
public:
  DumpASTAction() = default;
  ~DumpASTAction() override = default;

  [[nodiscard]] FrontendActionKind getKind() const noexcept override {
    return FrontendActionKind::DumpAST;
  }

  [[nodiscard]] const char *getActionName() const noexcept override {
    return "DumpASTAction";
  }

  [[nodiscard]] bool execute(FrontendContext &context) override;
};

class DumpTokensAction final : public FrontendAction {
public:
  DumpTokensAction() = default;
  ~DumpTokensAction() override = default;

  [[nodiscard]] FrontendActionKind getKind() const noexcept override {
    return FrontendActionKind::DumpTokens;
  }

  [[nodiscard]] const char *getActionName() const noexcept override {
    return "DumpTokensAction";
  }

  [[nodiscard]] bool execute(FrontendContext &context) override;
};

class PrintDiagnosticsOnlyAction final : public FrontendAction {
public:
  PrintDiagnosticsOnlyAction() = default;
  ~PrintDiagnosticsOnlyAction() override = default;

  [[nodiscard]] FrontendActionKind getKind() const noexcept override {
    return FrontendActionKind::PrintDiagnosticsOnly;
  }

  [[nodiscard]] const char *getActionName() const noexcept override {
    return "PrintDiagnosticsOnlyAction";
  }

  [[nodiscard]] bool execute(FrontendContext &context) override;
};

//===----------------------------------------------------------------------===//
// Action factory
//===----------------------------------------------------------------------===//

[[nodiscard]] std::unique_ptr<FrontendAction>
createFrontendAction(FrontendActionKind kind);

} // namespace frontend
} // namespace veyra

#endif // VEYRA_FRONTEND_FRONTENDACTION_H