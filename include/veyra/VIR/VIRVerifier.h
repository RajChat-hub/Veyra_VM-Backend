//===--- VIRVerifier.h - Veyra Intermediate Representation Verifier --------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public VIR verifier declarations for the Veyra compiler toolchain. This
// subsystem defines the stable VIR structural-verification interface used after
// VIR construction and before printing, optimization, or target lowering. It
// checks module, function, block, instruction, type, and value consistency in
// a deterministic, diagnostics-friendly, LLVM-friendly manner.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_VIR_VIRVERIFIER_H
#define VEYRA_VIR_VIRVERIFIER_H

#include "veyra/Basic/StringRef.h"
#include "veyra/VIR/VIRBlock.h"
#include "veyra/VIR/VIRFunction.h"
#include "veyra/VIR/VIRInst.h"
#include "veyra/VIR/VIRModule.h"
#include "veyra/VIR/VIRType.h"
#include "veyra/VIR/VIRValue.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vir {

//===----------------------------------------------------------------------===//
// Verification severity
//===----------------------------------------------------------------------===//

enum class VIRVerifySeverity : std::uint8_t {
  Note = 0,
  Warning,
  Error
};

[[nodiscard]] const char *toString(VIRVerifySeverity severity) noexcept;

//===----------------------------------------------------------------------===//
// Verification message
//===----------------------------------------------------------------------===//

class VIRVerifyMessage final {
public:
  VIRVerifyMessage() = default;

  VIRVerifyMessage(VIRVerifySeverity severity,
                   basic::StringRef text)
      : Severity_(severity),
        Text_(text.str()) {}

  [[nodiscard]] VIRVerifySeverity getSeverity() const noexcept {
    return Severity_;
  }

  void setSeverity(VIRVerifySeverity severity) noexcept {
    Severity_ = severity;
  }

  [[nodiscard]] basic::StringRef getText() const noexcept {
    return basic::StringRef(Text_);
  }

  void setText(basic::StringRef text) {
    Text_ = text.str();
  }

  [[nodiscard]] bool isError() const noexcept {
    return Severity_ == VIRVerifySeverity::Error;
  }

  [[nodiscard]] bool isWarning() const noexcept {
    return Severity_ == VIRVerifySeverity::Warning;
  }

  [[nodiscard]] bool isNote() const noexcept {
    return Severity_ == VIRVerifySeverity::Note;
  }

  [[nodiscard]] bool empty() const noexcept {
    return Text_.empty();
  }

private:
  VIRVerifySeverity Severity_ = VIRVerifySeverity::Error;
  std::string Text_;
};

//===----------------------------------------------------------------------===//
// Verification result
//===----------------------------------------------------------------------===//

class VIRVerifyResult final {
public:
  VIRVerifyResult() = default;

  [[nodiscard]] bool success() const noexcept {
    return ErrorCount_ == 0;
  }

  [[nodiscard]] bool failed() const noexcept {
    return !success();
  }

  [[nodiscard]] std::size_t getMessageCount() const noexcept {
    return Messages_.size();
  }

  [[nodiscard]] std::size_t getErrorCount() const noexcept {
    return ErrorCount_;
  }

  [[nodiscard]] std::size_t getWarningCount() const noexcept {
    return WarningCount_;
  }

  [[nodiscard]] const std::vector<VIRVerifyMessage> &getMessages() const noexcept {
    return Messages_;
  }

  [[nodiscard]] std::vector<VIRVerifyMessage> &getMessages() noexcept {
    return Messages_;
  }

  void clear() noexcept {
    Messages_.clear();
    ErrorCount_ = 0;
    WarningCount_ = 0;
  }

  void addMessage(const VIRVerifyMessage &message) {
    Messages_.push_back(message);
    accountMessage(Messages_.back());
  }

  void addMessage(VIRVerifyMessage &&message) {
    Messages_.push_back(std::move(message));
    accountMessage(Messages_.back());
  }

  void addNote(basic::StringRef text) {
    addMessage(VIRVerifyMessage(VIRVerifySeverity::Note, text));
  }

  void addWarning(basic::StringRef text) {
    addMessage(VIRVerifyMessage(VIRVerifySeverity::Warning, text));
  }

  void addError(basic::StringRef text) {
    addMessage(VIRVerifyMessage(VIRVerifySeverity::Error, text));
  }

private:
  void accountMessage(const VIRVerifyMessage &message) noexcept {
    if (message.isError()) {
      ++ErrorCount_;
    } else if (message.isWarning()) {
      ++WarningCount_;
    }
  }

private:
  std::vector<VIRVerifyMessage> Messages_;
  std::size_t ErrorCount_ = 0;
  std::size_t WarningCount_ = 0;
};

//===----------------------------------------------------------------------===//
// VIR verifier
//===----------------------------------------------------------------------===//

class VIRVerifier final {
public:
  VIRVerifier() = default;

  VIRVerifier(const VIRVerifier &) = delete;
  VIRVerifier &operator=(const VIRVerifier &) = delete;

  VIRVerifier(VIRVerifier &&) = delete;
  VIRVerifier &operator=(VIRVerifier &&) = delete;

  ~VIRVerifier() = default;

  //===--------------------------------------------------------------------===//
  // Verification entry points
  //===--------------------------------------------------------------------===//

  [[nodiscard]] VIRVerifyResult verifyModule(const VIRModule &module);
  [[nodiscard]] VIRVerifyResult verifyFunction(const VIRFunction &function);
  [[nodiscard]] VIRVerifyResult verifyBlock(const VIRBasicBlock &block);
  [[nodiscard]] VIRVerifyResult verifyInst(const VIRInst &inst);
  [[nodiscard]] VIRVerifyResult verifyType(const VIRType &type);
  [[nodiscard]] VIRVerifyResult verifyValue(const VIRValue &value);

  //===--------------------------------------------------------------------===//
  // State access
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const VIRVerifyResult &getLastResult() const noexcept {
    return LastResult_;
  }

  [[nodiscard]] VIRVerifyResult &getLastResult() noexcept {
    return LastResult_;
  }

  void clear() noexcept {
    LastResult_.clear();
  }

private:
  void verifyModuleImpl(const VIRModule &module);
  void verifyFunctionImpl(const VIRFunction &function);
  void verifyBlockImpl(const VIRBasicBlock &block);
  void verifyInstImpl(const VIRInst &inst);
  void verifyTypeImpl(const VIRType &type);
  void verifyValueImpl(const VIRValue &value);

  void verifyFunctionParams(const VIRFunction &function);
  void verifyFunctionBlocks(const VIRFunction &function);
  void verifyBlockInstructions(const VIRBasicBlock &block);
  void verifyInstOperands(const VIRInst &inst);
  void verifyFunctionSignature(const VIRType &type);
  void verifyStructFields(const VIRType &type);

  [[nodiscard]] bool isTerminatorKind(VIRInstKind kind) const noexcept;
  [[nodiscard]] bool isBranchKind(VIRInstKind kind) const noexcept;
  [[nodiscard]] bool requiresResultType(VIRInstKind kind) const noexcept;
  [[nodiscard]] bool allowsVoidResult(VIRInstKind kind) const noexcept;

  void reportError(basic::StringRef message);
  void reportWarning(basic::StringRef message);
  void reportNote(basic::StringRef message);

private:
  VIRVerifyResult LastResult_;
};

} // namespace vir
} // namespace veyra

#endif // VEYRA_VIR_VIRVERIFIER_H