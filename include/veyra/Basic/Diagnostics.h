//===--- Diagnostics.h - Compiler Diagnostics Infrastructure --------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public diagnostic engine declarations for the Veyra compiler toolchain.
// This subsystem provides stable support for reporting notes, warnings,
// errors, and fatal diagnostics with precise source locations and ranges
// across lexing, parsing, semantic analysis, VIR generation, and driver
// execution.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_BASIC_DIAGNOSTICS_H
#define VEYRA_BASIC_DIAGNOSTICS_H

#include "veyra/Basic/SourceLocation.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace veyra {
namespace basic {

enum class DiagnosticSeverity : std::uint8_t {
  Note = 0,
  Warning,
  Error,
  Fatal
};

enum class DiagnosticCategory : std::uint16_t {
  General = 0,
  Lex,
  Parse,
  Sema,
  VIR,
  LLVMBridge,
  Driver,
  Runtime
};

enum class DiagnosticID : std::uint32_t {
  Unknown = 0,

  // General
  General_UnexpectedFailure,
  General_InvalidState,

  // Lex
  Lex_InvalidCharacter,
  Lex_UnterminatedString,
  Lex_InvalidEscapeSequence,
  Lex_InvalidNumberLiteral,

  // Parse
  Parse_UnexpectedToken,
  Parse_ExpectedToken,
  Parse_ExpectedIdentifier,
  Parse_ExpectedType,
  Parse_ExpectedExpression,
  Parse_ExpectedDeclaration,
  Parse_ExpectedStatement,
  Parse_InvalidAssignmentTarget,

  // Sema
  Sema_UndeclaredIdentifier,
  Sema_Redefinition,
  Sema_TypeMismatch,
  Sema_InvalidConversion,
  Sema_NotCallable,
  Sema_InvalidReturnType,
  Sema_BreakOutsideLoop,
  Sema_ContinueOutsideLoop,
  Sema_MissingReturn,

  // VIR
  VIR_InvalidInstruction,
  VIR_TypeViolation,
  VIR_InvalidControlFlow,

  // LLVM bridge
  LLVMBridge_LoweringFailed,

  // Driver
  Driver_InvalidInvocation,
  Driver_InputNotFound,

  // Runtime
  Runtime_InternalError
};

struct DiagnosticNote final {
  SourceLocation Location;
  SourceRange Range;
  std::string Message;

  DiagnosticNote() = default;

  DiagnosticNote(SourceLocation loc, SourceRange range, std::string message)
      : Location(loc), Range(range), Message(std::move(message)) {}
};

struct Diagnostic final {
  DiagnosticID ID = DiagnosticID::Unknown;
  DiagnosticSeverity Severity = DiagnosticSeverity::Error;
  DiagnosticCategory Category = DiagnosticCategory::General;

  SourceLocation Location;
  SourceRange Range;

  std::string Message;
  std::vector<DiagnosticNote> Notes;

  Diagnostic() = default;

  Diagnostic(DiagnosticID id,
             DiagnosticSeverity severity,
             DiagnosticCategory category,
             SourceLocation location,
             SourceRange range,
             std::string message)
      : ID(id),
        Severity(severity),
        Category(category),
        Location(location),
        Range(range),
        Message(std::move(message)) {}
};

class DiagnosticConsumer {
public:
  virtual ~DiagnosticConsumer() = default;
  virtual void handleDiagnostic(const Diagnostic &diag) = 0;
};

class DiagnosticEngine final {
public:
  DiagnosticEngine() = default;

  void setConsumer(DiagnosticConsumer *consumer) noexcept;
  [[nodiscard]] DiagnosticConsumer *getConsumer() const noexcept;

  void report(const Diagnostic &diag);
  void report(DiagnosticID id,
              DiagnosticSeverity severity,
              DiagnosticCategory category,
              SourceLocation location,
              SourceRange range,
              std::string message);

  void note(SourceLocation location, std::string message);
  void warning(SourceLocation location, std::string message);
  void error(SourceLocation location, std::string message);
  void fatal(SourceLocation location, std::string message);

  void reportError(std::string message) {
    error(SourceLocation(), std::move(message));
  }

  void reportError(const char *message) {
    error(SourceLocation(), std::string(message ? message : ""));
  }

  void clear();

  [[nodiscard]] const std::vector<Diagnostic> &getDiagnostics() const noexcept;
  [[nodiscard]] std::size_t size() const noexcept;
  [[nodiscard]] bool empty() const noexcept;

  [[nodiscard]] std::uint32_t getNoteCount() const noexcept;
  [[nodiscard]] std::uint32_t getWarningCount() const noexcept;
  [[nodiscard]] std::uint32_t getErrorCount() const noexcept;
  [[nodiscard]] std::uint32_t getFatalCount() const noexcept;

  [[nodiscard]] bool hasWarnings() const noexcept;
  [[nodiscard]] bool hasErrors() const noexcept;
  [[nodiscard]] bool hasFatals() const noexcept;
  [[nodiscard]] bool hasAnyFailure() const noexcept;

private:
  void recordSeverity(DiagnosticSeverity severity) noexcept;

private:
  DiagnosticConsumer *Consumer_ = nullptr;
  std::vector<Diagnostic> Diagnostics_;

  std::uint32_t NoteCount_ = 0;
  std::uint32_t WarningCount_ = 0;
  std::uint32_t ErrorCount_ = 0;
  std::uint32_t FatalCount_ = 0;
};

class TextDiagnosticConsumer final : public DiagnosticConsumer {
public:
  void handleDiagnostic(const Diagnostic &diag) override;
  [[nodiscard]] const std::vector<std::string> &getRenderedDiagnostics() const noexcept;
  void clear();

private:
  std::vector<std::string> Rendered_;
};

[[nodiscard]] const char *toString(DiagnosticSeverity severity) noexcept;
[[nodiscard]] const char *toString(DiagnosticCategory category) noexcept;
[[nodiscard]] const char *toString(DiagnosticID id) noexcept;

[[nodiscard]] DiagnosticCategory getCategoryForDiagnostic(DiagnosticID id) noexcept;
[[nodiscard]] DiagnosticSeverity getDefaultSeverityForDiagnostic(DiagnosticID id) noexcept;

[[nodiscard]] std::string formatDiagnostic(const Diagnostic &diag);
[[nodiscard]] std::string formatDiagnosticHeader(const Diagnostic &diag);
[[nodiscard]] std::string formatDiagnosticLocation(const Diagnostic &diag);

} // namespace basic
} // namespace veyra

#endif // VEYRA_BASIC_DIAGNOSTICS_H