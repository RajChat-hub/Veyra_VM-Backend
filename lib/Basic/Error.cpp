//===--- Error.cpp - Structured Compiler Error Support --------------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation of structured error support for the Veyra compiler toolchain.
// This file provides stable string conversion, category mapping, and formatted
// rendering for non-exception error transport across foundational compiler
// subsystems such as file handling, source management, lexing, parsing,
// semantic analysis, VIR construction, LLVM lowering, and driver execution.
//
//===----------------------------------------------------------------------===//

#include "veyra/Basic/Error.h"

#include <sstream>

namespace veyra {
namespace basic {

const char *toString(ErrorCategory category) noexcept {
  switch (category) {
  case ErrorCategory::None:
    return "none";
  case ErrorCategory::General:
    return "general";
  case ErrorCategory::FileSystem:
    return "filesystem";
  case ErrorCategory::Source:
    return "source";
  case ErrorCategory::Lex:
    return "lex";
  case ErrorCategory::Parse:
    return "parse";
  case ErrorCategory::Sema:
    return "sema";
  case ErrorCategory::VIR:
    return "vir";
  case ErrorCategory::LLVMBridge:
    return "llvmbridge";
  case ErrorCategory::Driver:
    return "driver";
  case ErrorCategory::Runtime:
    return "runtime";
  case ErrorCategory::Internal:
    return "internal";
  }
  return "unknown";
}

const char *toString(ErrorCode code) noexcept {
  switch (code) {
  case ErrorCode::None:
    return "None";
  case ErrorCode::Unknown:
    return "Unknown";
  case ErrorCode::InvalidArgument:
    return "InvalidArgument";
  case ErrorCode::InvalidState:
    return "InvalidState";
  case ErrorCode::NotImplemented:
    return "NotImplemented";
  case ErrorCode::Unsupported:
    return "Unsupported";
  case ErrorCode::FileNotFound:
    return "FileNotFound";
  case ErrorCode::FileReadFailed:
    return "FileReadFailed";
  case ErrorCode::FileWriteFailed:
    return "FileWriteFailed";
  case ErrorCode::InvalidEncoding:
    return "InvalidEncoding";
  case ErrorCode::InvalidSourceLocation:
    return "InvalidSourceLocation";
  case ErrorCode::InvalidCharacter:
    return "InvalidCharacter";
  case ErrorCode::UnterminatedString:
    return "UnterminatedString";
  case ErrorCode::InvalidEscapeSequence:
    return "InvalidEscapeSequence";
  case ErrorCode::InvalidNumberLiteral:
    return "InvalidNumberLiteral";
  case ErrorCode::UnexpectedToken:
    return "UnexpectedToken";
  case ErrorCode::ExpectedToken:
    return "ExpectedToken";
  case ErrorCode::ExpectedIdentifier:
    return "ExpectedIdentifier";
  case ErrorCode::ExpectedType:
    return "ExpectedType";
  case ErrorCode::ExpectedExpression:
    return "ExpectedExpression";
  case ErrorCode::ExpectedStatement:
    return "ExpectedStatement";
  case ErrorCode::ExpectedDeclaration:
    return "ExpectedDeclaration";
  case ErrorCode::UndeclaredIdentifier:
    return "UndeclaredIdentifier";
  case ErrorCode::Redefinition:
    return "Redefinition";
  case ErrorCode::TypeMismatch:
    return "TypeMismatch";
  case ErrorCode::InvalidConversion:
    return "InvalidConversion";
  case ErrorCode::NotCallable:
    return "NotCallable";
  case ErrorCode::InvalidReturnType:
    return "InvalidReturnType";
  case ErrorCode::InvalidInstruction:
    return "InvalidInstruction";
  case ErrorCode::InvalidControlFlow:
    return "InvalidControlFlow";
  case ErrorCode::InvalidTypeState:
    return "InvalidTypeState";
  case ErrorCode::LoweringFailed:
    return "LoweringFailed";
  case ErrorCode::BackendEmissionFailed:
    return "BackendEmissionFailed";
  case ErrorCode::InvalidInvocation:
    return "InvalidInvocation";
  case ErrorCode::InvalidInput:
    return "InvalidInput";
  case ErrorCode::MissingInput:
    return "MissingInput";
  case ErrorCode::RuntimeFailure:
    return "RuntimeFailure";
  case ErrorCode::InternalInvariantFailure:
    return "InternalInvariantFailure";
  }
  return "Unknown";
}

ErrorCategory getCategoryForErrorCode(ErrorCode code) noexcept {
  switch (code) {
  case ErrorCode::None:
    return ErrorCategory::None;

  case ErrorCode::Unknown:
  case ErrorCode::InvalidArgument:
  case ErrorCode::InvalidState:
  case ErrorCode::NotImplemented:
  case ErrorCode::Unsupported:
    return ErrorCategory::General;

  case ErrorCode::FileNotFound:
  case ErrorCode::FileReadFailed:
  case ErrorCode::FileWriteFailed:
    return ErrorCategory::FileSystem;

  case ErrorCode::InvalidEncoding:
  case ErrorCode::InvalidSourceLocation:
    return ErrorCategory::Source;

  case ErrorCode::InvalidCharacter:
  case ErrorCode::UnterminatedString:
  case ErrorCode::InvalidEscapeSequence:
  case ErrorCode::InvalidNumberLiteral:
    return ErrorCategory::Lex;

  case ErrorCode::UnexpectedToken:
  case ErrorCode::ExpectedToken:
  case ErrorCode::ExpectedIdentifier:
  case ErrorCode::ExpectedType:
  case ErrorCode::ExpectedExpression:
  case ErrorCode::ExpectedStatement:
  case ErrorCode::ExpectedDeclaration:
    return ErrorCategory::Parse;

  case ErrorCode::UndeclaredIdentifier:
  case ErrorCode::Redefinition:
  case ErrorCode::TypeMismatch:
  case ErrorCode::InvalidConversion:
  case ErrorCode::NotCallable:
  case ErrorCode::InvalidReturnType:
    return ErrorCategory::Sema;

  case ErrorCode::InvalidInstruction:
  case ErrorCode::InvalidControlFlow:
  case ErrorCode::InvalidTypeState:
    return ErrorCategory::VIR;

  case ErrorCode::LoweringFailed:
  case ErrorCode::BackendEmissionFailed:
    return ErrorCategory::LLVMBridge;

  case ErrorCode::InvalidInvocation:
  case ErrorCode::InvalidInput:
  case ErrorCode::MissingInput:
    return ErrorCategory::Driver;

  case ErrorCode::RuntimeFailure:
    return ErrorCategory::Runtime;

  case ErrorCode::InternalInvariantFailure:
    return ErrorCategory::Internal;
  }

  return ErrorCategory::General;
}

std::string formatError(const Error &error) {
  if (error.ok())
    return "success";

  std::ostringstream out;

  if (error.hasLocation()) {
    out << toString(error.getLocation()) << ": ";
  } else if (error.hasRange()) {
    out << toString(error.getRange()) << ": ";
  }

  out << "error[" << toString(error.getCategory())
      << "/" << toString(error.getCode()) << "]";

  if (!error.getMessage().empty()) {
    out << ": " << error.getMessage();
  }

  return out.str();
}

} // namespace basic
} // namespace veyra