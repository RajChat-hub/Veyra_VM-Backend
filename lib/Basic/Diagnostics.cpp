//===--- Diagnostics.cpp - Compiler Diagnostics Infrastructure ------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation of the Veyra diagnostic engine. This file provides diagnostic
// classification, default severities, textual formatting, counting, storage,
// and consumer dispatch for compiler diagnostics produced by the lexer, parser,
// semantic analyzer, VIR subsystem, LLVM bridge, runtime support, and driver.
//
//===----------------------------------------------------------------------===//

#include "veyra/Basic/Diagnostics.h"

#include <sstream>
#include <utility>

namespace veyra {
namespace basic {

void DiagnosticEngine::setConsumer(DiagnosticConsumer *consumer) noexcept {
  Consumer_ = consumer;
}

DiagnosticConsumer *DiagnosticEngine::getConsumer() const noexcept {
  return Consumer_;
}

void DiagnosticEngine::recordSeverity(DiagnosticSeverity severity) noexcept {
  switch (severity) {
  case DiagnosticSeverity::Note:
    ++NoteCount_;
    break;
  case DiagnosticSeverity::Warning:
    ++WarningCount_;
    break;
  case DiagnosticSeverity::Error:
    ++ErrorCount_;
    break;
  case DiagnosticSeverity::Fatal:
    ++FatalCount_;
    break;
  }
}

void DiagnosticEngine::report(const Diagnostic &diag) {
  Diagnostics_.push_back(diag);
  recordSeverity(diag.Severity);

  if (Consumer_ != nullptr) {
    Consumer_->handleDiagnostic(Diagnostics_.back());
  }
}

void DiagnosticEngine::report(DiagnosticID id,
                              DiagnosticSeverity severity,
                              DiagnosticCategory category,
                              SourceLocation location,
                              SourceRange range,
                              std::string message) {
  report(Diagnostic(id, severity, category, location, range, std::move(message)));
}

void DiagnosticEngine::note(SourceLocation location, std::string message) {
  report(DiagnosticID::Unknown,
         DiagnosticSeverity::Note,
         DiagnosticCategory::General,
         location,
         SourceRange(),
         std::move(message));
}

void DiagnosticEngine::warning(SourceLocation location, std::string message) {
  report(DiagnosticID::Unknown,
         DiagnosticSeverity::Warning,
         DiagnosticCategory::General,
         location,
         SourceRange(),
         std::move(message));
}

void DiagnosticEngine::error(SourceLocation location, std::string message) {
  report(DiagnosticID::Unknown,
         DiagnosticSeverity::Error,
         DiagnosticCategory::General,
         location,
         SourceRange(),
         std::move(message));
}

void DiagnosticEngine::fatal(SourceLocation location, std::string message) {
  report(DiagnosticID::Unknown,
         DiagnosticSeverity::Fatal,
         DiagnosticCategory::General,
         location,
         SourceRange(),
         std::move(message));
}

void DiagnosticEngine::clear() {
  Diagnostics_.clear();
  NoteCount_ = 0;
  WarningCount_ = 0;
  ErrorCount_ = 0;
  FatalCount_ = 0;
}

const std::vector<Diagnostic> &DiagnosticEngine::getDiagnostics() const noexcept {
  return Diagnostics_;
}

std::size_t DiagnosticEngine::size() const noexcept {
  return Diagnostics_.size();
}

bool DiagnosticEngine::empty() const noexcept {
  return Diagnostics_.empty();
}

std::uint32_t DiagnosticEngine::getNoteCount() const noexcept {
  return NoteCount_;
}

std::uint32_t DiagnosticEngine::getWarningCount() const noexcept {
  return WarningCount_;
}

std::uint32_t DiagnosticEngine::getErrorCount() const noexcept {
  return ErrorCount_;
}

std::uint32_t DiagnosticEngine::getFatalCount() const noexcept {
  return FatalCount_;
}

bool DiagnosticEngine::hasWarnings() const noexcept {
  return WarningCount_ != 0;
}

bool DiagnosticEngine::hasErrors() const noexcept {
  return ErrorCount_ != 0;
}

bool DiagnosticEngine::hasFatals() const noexcept {
  return FatalCount_ != 0;
}

bool DiagnosticEngine::hasAnyFailure() const noexcept {
  return hasErrors() || hasFatals();
}

void TextDiagnosticConsumer::handleDiagnostic(const Diagnostic &diag) {
  Rendered_.push_back(formatDiagnostic(diag));
}

const std::vector<std::string> &TextDiagnosticConsumer::getRenderedDiagnostics() const noexcept {
  return Rendered_;
}

void TextDiagnosticConsumer::clear() {
  Rendered_.clear();
}

const char *toString(DiagnosticSeverity severity) noexcept {
  switch (severity) {
  case DiagnosticSeverity::Note:
    return "note";
  case DiagnosticSeverity::Warning:
    return "warning";
  case DiagnosticSeverity::Error:
    return "error";
  case DiagnosticSeverity::Fatal:
    return "fatal";
  }
  return "unknown";
}

const char *toString(DiagnosticCategory category) noexcept {
  switch (category) {
  case DiagnosticCategory::General:
    return "general";
  case DiagnosticCategory::Lex:
    return "lex";
  case DiagnosticCategory::Parse:
    return "parse";
  case DiagnosticCategory::Sema:
    return "sema";
  case DiagnosticCategory::VIR:
    return "vir";
  case DiagnosticCategory::LLVMBridge:
    return "llvmbridge";
  case DiagnosticCategory::Driver:
    return "driver";
  case DiagnosticCategory::Runtime:
    return "runtime";
  }
  return "unknown";
}

const char *toString(DiagnosticID id) noexcept {
  switch (id) {
  case DiagnosticID::Unknown:
    return "Unknown";
  case DiagnosticID::General_UnexpectedFailure:
    return "General_UnexpectedFailure";
  case DiagnosticID::General_InvalidState:
    return "General_InvalidState";
  case DiagnosticID::Lex_InvalidCharacter:
    return "Lex_InvalidCharacter";
  case DiagnosticID::Lex_UnterminatedString:
    return "Lex_UnterminatedString";
  case DiagnosticID::Lex_InvalidEscapeSequence:
    return "Lex_InvalidEscapeSequence";
  case DiagnosticID::Lex_InvalidNumberLiteral:
    return "Lex_InvalidNumberLiteral";
  case DiagnosticID::Parse_UnexpectedToken:
    return "Parse_UnexpectedToken";
  case DiagnosticID::Parse_ExpectedToken:
    return "Parse_ExpectedToken";
  case DiagnosticID::Parse_ExpectedIdentifier:
    return "Parse_ExpectedIdentifier";
  case DiagnosticID::Parse_ExpectedType:
    return "Parse_ExpectedType";
  case DiagnosticID::Parse_ExpectedExpression:
    return "Parse_ExpectedExpression";
  case DiagnosticID::Parse_ExpectedDeclaration:
    return "Parse_ExpectedDeclaration";
  case DiagnosticID::Parse_ExpectedStatement:
    return "Parse_ExpectedStatement";
  case DiagnosticID::Parse_InvalidAssignmentTarget:
    return "Parse_InvalidAssignmentTarget";
  case DiagnosticID::Sema_UndeclaredIdentifier:
    return "Sema_UndeclaredIdentifier";
  case DiagnosticID::Sema_Redefinition:
    return "Sema_Redefinition";
  case DiagnosticID::Sema_TypeMismatch:
    return "Sema_TypeMismatch";
  case DiagnosticID::Sema_InvalidConversion:
    return "Sema_InvalidConversion";
  case DiagnosticID::Sema_NotCallable:
    return "Sema_NotCallable";
  case DiagnosticID::Sema_InvalidReturnType:
    return "Sema_InvalidReturnType";
  case DiagnosticID::Sema_BreakOutsideLoop:
    return "Sema_BreakOutsideLoop";
  case DiagnosticID::Sema_ContinueOutsideLoop:
    return "Sema_ContinueOutsideLoop";
  case DiagnosticID::Sema_MissingReturn:
    return "Sema_MissingReturn";
  case DiagnosticID::VIR_InvalidInstruction:
    return "VIR_InvalidInstruction";
  case DiagnosticID::VIR_TypeViolation:
    return "VIR_TypeViolation";
  case DiagnosticID::VIR_InvalidControlFlow:
    return "VIR_InvalidControlFlow";
  case DiagnosticID::LLVMBridge_LoweringFailed:
    return "LLVMBridge_LoweringFailed";
  case DiagnosticID::Driver_InvalidInvocation:
    return "Driver_InvalidInvocation";
  case DiagnosticID::Driver_InputNotFound:
    return "Driver_InputNotFound";
  case DiagnosticID::Runtime_InternalError:
    return "Runtime_InternalError";
  }
  return "Unknown";
}

DiagnosticCategory getCategoryForDiagnostic(DiagnosticID id) noexcept {
  switch (id) {
  case DiagnosticID::Lex_InvalidCharacter:
  case DiagnosticID::Lex_UnterminatedString:
  case DiagnosticID::Lex_InvalidEscapeSequence:
  case DiagnosticID::Lex_InvalidNumberLiteral:
    return DiagnosticCategory::Lex;

  case DiagnosticID::Parse_UnexpectedToken:
  case DiagnosticID::Parse_ExpectedToken:
  case DiagnosticID::Parse_ExpectedIdentifier:
  case DiagnosticID::Parse_ExpectedType:
  case DiagnosticID::Parse_ExpectedExpression:
  case DiagnosticID::Parse_ExpectedDeclaration:
  case DiagnosticID::Parse_ExpectedStatement:
  case DiagnosticID::Parse_InvalidAssignmentTarget:
    return DiagnosticCategory::Parse;

  case DiagnosticID::Sema_UndeclaredIdentifier:
  case DiagnosticID::Sema_Redefinition:
  case DiagnosticID::Sema_TypeMismatch:
  case DiagnosticID::Sema_InvalidConversion:
  case DiagnosticID::Sema_NotCallable:
  case DiagnosticID::Sema_InvalidReturnType:
  case DiagnosticID::Sema_BreakOutsideLoop:
  case DiagnosticID::Sema_ContinueOutsideLoop:
  case DiagnosticID::Sema_MissingReturn:
    return DiagnosticCategory::Sema;

  case DiagnosticID::VIR_InvalidInstruction:
  case DiagnosticID::VIR_TypeViolation:
  case DiagnosticID::VIR_InvalidControlFlow:
    return DiagnosticCategory::VIR;

  case DiagnosticID::LLVMBridge_LoweringFailed:
    return DiagnosticCategory::LLVMBridge;

  case DiagnosticID::Driver_InvalidInvocation:
  case DiagnosticID::Driver_InputNotFound:
    return DiagnosticCategory::Driver;

  case DiagnosticID::Runtime_InternalError:
    return DiagnosticCategory::Runtime;

  case DiagnosticID::General_UnexpectedFailure:
  case DiagnosticID::General_InvalidState:
  case DiagnosticID::Unknown:
    return DiagnosticCategory::General;
  }

  return DiagnosticCategory::General;
}

DiagnosticSeverity getDefaultSeverityForDiagnostic(DiagnosticID id) noexcept {
  switch (id) {
  case DiagnosticID::Unknown:
    return DiagnosticSeverity::Error;

  case DiagnosticID::General_UnexpectedFailure:
  case DiagnosticID::General_InvalidState:
  case DiagnosticID::Lex_InvalidCharacter:
  case DiagnosticID::Lex_UnterminatedString:
  case DiagnosticID::Lex_InvalidEscapeSequence:
  case DiagnosticID::Lex_InvalidNumberLiteral:
  case DiagnosticID::Parse_UnexpectedToken:
  case DiagnosticID::Parse_ExpectedToken:
  case DiagnosticID::Parse_ExpectedIdentifier:
  case DiagnosticID::Parse_ExpectedType:
  case DiagnosticID::Parse_ExpectedExpression:
  case DiagnosticID::Parse_ExpectedDeclaration:
  case DiagnosticID::Parse_ExpectedStatement:
  case DiagnosticID::Parse_InvalidAssignmentTarget:
  case DiagnosticID::Sema_UndeclaredIdentifier:
  case DiagnosticID::Sema_Redefinition:
  case DiagnosticID::Sema_TypeMismatch:
  case DiagnosticID::Sema_InvalidConversion:
  case DiagnosticID::Sema_NotCallable:
  case DiagnosticID::Sema_InvalidReturnType:
  case DiagnosticID::Sema_BreakOutsideLoop:
  case DiagnosticID::Sema_ContinueOutsideLoop:
  case DiagnosticID::Sema_MissingReturn:
  case DiagnosticID::VIR_InvalidInstruction:
  case DiagnosticID::VIR_TypeViolation:
  case DiagnosticID::VIR_InvalidControlFlow:
  case DiagnosticID::LLVMBridge_LoweringFailed:
  case DiagnosticID::Driver_InvalidInvocation:
  case DiagnosticID::Driver_InputNotFound:
  case DiagnosticID::Runtime_InternalError:
    return DiagnosticSeverity::Error;
  }

  return DiagnosticSeverity::Error;
}

std::string formatDiagnosticLocation(const Diagnostic &diag) {
  std::ostringstream out;

  if (diag.Location.isValid()) {
    out << toString(diag.Location);
  } else if (diag.Range.isValid()) {
    out << toString(diag.Range);
  } else {
    out << "<unknown-location>";
  }

  return out.str();
}

std::string formatDiagnosticHeader(const Diagnostic &diag) {
  std::ostringstream out;
  out << formatDiagnosticLocation(diag)
      << ": "
      << toString(diag.Severity)
      << "[" << toString(diag.Category) << "/"
      << toString(diag.ID) << "]";
  return out.str();
}

std::string formatDiagnostic(const Diagnostic &diag) {
  std::ostringstream out;
  out << formatDiagnosticHeader(diag) << ": " << diag.Message;

  for (const auto &note : diag.Notes) {
    out << '\n'
        << "  note";
    if (note.Location.isValid()) {
      out << " at " << toString(note.Location);
    } else if (note.Range.isValid()) {
      out << " at " << toString(note.Range);
    }
    out << ": " << note.Message;
  }

  return out.str();
}

} // namespace basic
} // namespace veyra