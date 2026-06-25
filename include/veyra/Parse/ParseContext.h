//===--- ParseContext.h - Veyra Parser Shared Parse State -----------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public parser shared-context declarations for the Veyra compiler toolchain.
// This subsystem defines lightweight, header-only shared parser state used by
// the recursive-descent parser to coordinate nesting depth, recovery mode,
// parsing limits, and high-level parse configuration across declaration,
// statement, expression, and type parsing.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_PARSE_PARSECONTEXT_H
#define VEYRA_PARSE_PARSECONTEXT_H

#include "veyra/Basic/Diagnostics.h"
#include "veyra/Basic/SourceManager.h"

#include <cstddef>
#include <cstdint>

namespace veyra {
namespace parse {

enum class ParseMode : std::uint8_t {
  FullSourceFile = 0,
  TopLevelDecl,
  Statement,
  Expression,
  Type
};

[[nodiscard]] inline const char *toString(ParseMode mode) noexcept {
  switch (mode) {
    case ParseMode::FullSourceFile:
      return "FullSourceFile";
    case ParseMode::TopLevelDecl:
      return "TopLevelDecl";
    case ParseMode::Statement:
      return "Statement";
    case ParseMode::Expression:
      return "Expression";
    case ParseMode::Type:
      return "Type";
    default:
      return "Unknown";
  }
}

struct ParseLimits final {
  std::size_t MaxNestingDepth = 512;
  std::size_t MaxErrorCount = 100;
};

class ParseContext final {
public:
  ParseContext(basic::SourceManager &sourceManager,
               basic::DiagnosticEngine &diagnostics,
               ParseMode mode = ParseMode::FullSourceFile) noexcept
      : SourceManager_(sourceManager),
        Diagnostics_(diagnostics),
        Mode_(mode) {}

  ParseContext(const ParseContext &) = delete;
  ParseContext &operator=(const ParseContext &) = delete;

  ParseContext(ParseContext &&) = delete;
  ParseContext &operator=(ParseContext &&) = delete;

  ~ParseContext() = default;

  [[nodiscard]] basic::SourceManager &getSourceManager() noexcept {
    return SourceManager_;
  }

  [[nodiscard]] const basic::SourceManager &getSourceManager() const noexcept {
    return SourceManager_;
  }

  [[nodiscard]] basic::DiagnosticEngine &getDiagnostics() noexcept {
    return Diagnostics_;
  }

  [[nodiscard]] const basic::DiagnosticEngine &getDiagnostics() const noexcept {
    return Diagnostics_;
  }

  [[nodiscard]] ParseMode getMode() const noexcept {
    return Mode_;
  }

  void setMode(ParseMode mode) noexcept {
    Mode_ = mode;
  }

  [[nodiscard]] const ParseLimits &getLimits() const noexcept {
    return Limits_;
  }

  [[nodiscard]] ParseLimits &getLimits() noexcept {
    return Limits_;
  }

  void setLimits(const ParseLimits &limits) noexcept {
    Limits_ = limits;
  }

  [[nodiscard]] std::size_t getCurrentNestingDepth() const noexcept {
    return CurrentNestingDepth_;
  }

  [[nodiscard]] bool enterNestingLevel() noexcept {
    if (CurrentNestingDepth_ >= Limits_.MaxNestingDepth) {
      return false;
    }
    ++CurrentNestingDepth_;
    return true;
  }

  void leaveNestingLevel() noexcept {
    if (CurrentNestingDepth_ > 0) {
      --CurrentNestingDepth_;
    }
  }

  [[nodiscard]] bool hasReachedNestingLimit() const noexcept {
    return CurrentNestingDepth_ >= Limits_.MaxNestingDepth;
  }

  [[nodiscard]] std::size_t getErrorCount() const noexcept {
    return ErrorCount_;
  }

  void noteError() noexcept {
    ++ErrorCount_;
  }

  void resetErrorCount() noexcept {
    ErrorCount_ = 0;
  }

  [[nodiscard]] bool hasTooManyErrors() const noexcept {
    return ErrorCount_ >= Limits_.MaxErrorCount;
  }

  [[nodiscard]] bool isInRecoveryMode() const noexcept {
    return RecoveryMode_;
  }

  void enterRecoveryMode() noexcept {
    RecoveryMode_ = true;
  }

  void leaveRecoveryMode() noexcept {
    RecoveryMode_ = false;
  }

  [[nodiscard]] bool allowRecovery() const noexcept {
    return AllowRecovery_;
  }

  void setAllowRecovery(bool value) noexcept {
    AllowRecovery_ = value;
  }

  [[nodiscard]] bool isSpeculativeParsingEnabled() const noexcept {
    return SpeculativeParsingEnabled_;
  }

  void setSpeculativeParsingEnabled(bool value) noexcept {
    SpeculativeParsingEnabled_ = value;
  }

  [[nodiscard]] bool isInsideLoop() const noexcept {
    return LoopDepth_ > 0;
  }

  [[nodiscard]] std::size_t getLoopDepth() const noexcept {
    return LoopDepth_;
  }

  void enterLoop() noexcept {
    ++LoopDepth_;
  }

  void leaveLoop() noexcept {
    if (LoopDepth_ > 0) {
      --LoopDepth_;
    }
  }

  [[nodiscard]] bool isInsideFunction() const noexcept {
    return FunctionDepth_ > 0;
  }

  [[nodiscard]] std::size_t getFunctionDepth() const noexcept {
    return FunctionDepth_;
  }

  void enterFunction() noexcept {
    ++FunctionDepth_;
  }

  void leaveFunction() noexcept {
    if (FunctionDepth_ > 0) {
      --FunctionDepth_;
    }
  }

  void resetTransientState() noexcept {
    RecoveryMode_ = false;
    CurrentNestingDepth_ = 0;
    LoopDepth_ = 0;
    FunctionDepth_ = 0;
  }

private:
  basic::SourceManager &SourceManager_;
  basic::DiagnosticEngine &Diagnostics_;
  ParseMode Mode_ = ParseMode::FullSourceFile;
  ParseLimits Limits_;

  std::size_t CurrentNestingDepth_ = 0;
  std::size_t ErrorCount_ = 0;
  std::size_t LoopDepth_ = 0;
  std::size_t FunctionDepth_ = 0;

  bool RecoveryMode_ = false;
  bool AllowRecovery_ = true;
  bool SpeculativeParsingEnabled_ = false;
};

//===----------------------------------------------------------------------===//
// Small RAII helpers
//===----------------------------------------------------------------------===//

class ParseNestingScope final {
public:
  explicit ParseNestingScope(ParseContext &context) noexcept
      : Context_(context),
        Entered_(context.enterNestingLevel()) {}

  ParseNestingScope(const ParseNestingScope &) = delete;
  ParseNestingScope &operator=(const ParseNestingScope &) = delete;

  ~ParseNestingScope() {
    if (Entered_) {
      Context_.leaveNestingLevel();
    }
  }

  [[nodiscard]] bool entered() const noexcept {
    return Entered_;
  }

private:
  ParseContext &Context_;
  bool Entered_ = false;
};

class ParseLoopScope final {
public:
  explicit ParseLoopScope(ParseContext &context) noexcept
      : Context_(context) {
    Context_.enterLoop();
  }

  ParseLoopScope(const ParseLoopScope &) = delete;
  ParseLoopScope &operator=(const ParseLoopScope &) = delete;

  ~ParseLoopScope() {
    Context_.leaveLoop();
  }

private:
  ParseContext &Context_;
};

class ParseFunctionScope final {
public:
  explicit ParseFunctionScope(ParseContext &context) noexcept
      : Context_(context) {
    Context_.enterFunction();
  }

  ParseFunctionScope(const ParseFunctionScope &) = delete;
  ParseFunctionScope &operator=(const ParseFunctionScope &) = delete;

  ~ParseFunctionScope() {
    Context_.leaveFunction();
  }

private:
  ParseContext &Context_;
};

} // namespace parse
} // namespace veyra

#endif // VEYRA_PARSE_PARSECONTEXT_H