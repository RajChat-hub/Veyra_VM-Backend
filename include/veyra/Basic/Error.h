//===--- Error.h - Structured Compiler Error Support ----------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public structured error declarations for the Veyra compiler toolchain.
// This subsystem provides lightweight programmatic error transport across
// foundational compiler layers, complementing the diagnostic engine with
// stable error codes, categories, source attachment, and formatted messages.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_BASIC_ERROR_H
#define VEYRA_BASIC_ERROR_H

#include "veyra/Basic/SourceLocation.h"

#include <cstdint>
#include <string>
#include <utility>

namespace veyra {
namespace basic {

enum class ErrorCategory : std::uint8_t {
  None = 0,
  General,
  FileSystem,
  Source,
  Lex,
  Parse,
  Sema,
  VIR,
  LLVMBridge,
  Driver,
  Runtime,
  Internal
};

enum class ErrorCode : std::uint32_t {
  None = 0,

  // General
  Unknown,
  InvalidArgument,
  InvalidState,
  NotImplemented,
  Unsupported,

  // File / source
  FileNotFound,
  FileReadFailed,
  FileWriteFailed,
  InvalidEncoding,
  InvalidSourceLocation,

  // Lex
  InvalidCharacter,
  UnterminatedString,
  InvalidEscapeSequence,
  InvalidNumberLiteral,

  // Parse
  UnexpectedToken,
  ExpectedToken,
  ExpectedIdentifier,
  ExpectedType,
  ExpectedExpression,
  ExpectedStatement,
  ExpectedDeclaration,

  // Sema
  UndeclaredIdentifier,
  Redefinition,
  TypeMismatch,
  InvalidConversion,
  NotCallable,
  InvalidReturnType,

  // VIR
  InvalidInstruction,
  InvalidControlFlow,
  InvalidTypeState,

  // LLVM bridge
  LoweringFailed,
  BackendEmissionFailed,

  // Driver
  InvalidInvocation,
  InvalidInput,
  MissingInput,

  // Runtime
  RuntimeFailure,

  // Internal
  InternalInvariantFailure
};

class Error final {
public:
  Error() = default;

  Error(ErrorCode code,
        ErrorCategory category,
        std::string message)
      : Code_(code),
        Category_(category),
        Message_(std::move(message)) {}

  Error(ErrorCode code,
        ErrorCategory category,
        SourceLocation location,
        SourceRange range,
        std::string message)
      : Code_(code),
        Category_(category),
        Location_(location),
        Range_(range),
        Message_(std::move(message)) {}

  [[nodiscard]] static Error success() noexcept {
    return Error();
  }

  [[nodiscard]] static Error failure(ErrorCode code,
                                     ErrorCategory category,
                                     std::string message) {
    return Error(code, category, std::move(message));
  }

  [[nodiscard]] static Error failure(ErrorCode code,
                                     ErrorCategory category,
                                     SourceLocation location,
                                     SourceRange range,
                                     std::string message) {
    return Error(code, category, location, range, std::move(message));
  }

  [[nodiscard]] bool ok() const noexcept {
    return Code_ == ErrorCode::None;
  }

  [[nodiscard]] bool failed() const noexcept {
    return !ok();
  }

  [[nodiscard]] ErrorCode getCode() const noexcept {
    return Code_;
  }

  [[nodiscard]] ErrorCategory getCategory() const noexcept {
    return Category_;
  }

  [[nodiscard]] const SourceLocation &getLocation() const noexcept {
    return Location_;
  }

  [[nodiscard]] const SourceRange &getRange() const noexcept {
    return Range_;
  }

  [[nodiscard]] const std::string &getMessage() const noexcept {
    return Message_;
  }

  void setLocation(SourceLocation location) noexcept {
    Location_ = location;
  }

  void setRange(SourceRange range) noexcept {
    Range_ = range;
  }

  void setMessage(std::string message) {
    Message_ = std::move(message);
  }

  [[nodiscard]] bool hasLocation() const noexcept {
    return Location_.isValid();
  }

  [[nodiscard]] bool hasRange() const noexcept {
    return Range_.isValid();
  }

  [[nodiscard]] explicit operator bool() const noexcept {
    return failed();
  }

private:
  ErrorCode Code_ = ErrorCode::None;
  ErrorCategory Category_ = ErrorCategory::None;
  SourceLocation Location_;
  SourceRange Range_;
  std::string Message_;
};

[[nodiscard]] const char *toString(ErrorCategory category) noexcept;
[[nodiscard]] const char *toString(ErrorCode code) noexcept;

[[nodiscard]] ErrorCategory getCategoryForErrorCode(ErrorCode code) noexcept;
[[nodiscard]] std::string formatError(const Error &error);

template <typename T>
class ErrorOr final {
public:
  ErrorOr(const T &value)
      : HasValue_(true), Value_(value), Error_(Error::success()) {}

  ErrorOr(T &&value)
      : HasValue_(true), Value_(std::move(value)), Error_(Error::success()) {}

  ErrorOr(const Error &error)
      : HasValue_(false), Value_(), Error_(error) {}

  ErrorOr(Error &&error)
      : HasValue_(false), Value_(), Error_(std::move(error)) {}

  [[nodiscard]] bool hasValue() const noexcept {
    return HasValue_;
  }

  [[nodiscard]] bool hasError() const noexcept {
    return !HasValue_;
  }

  [[nodiscard]] const T &getValue() const noexcept {
    return Value_;
  }

  [[nodiscard]] T &getValue() noexcept {
    return Value_;
  }

  [[nodiscard]] const Error &getError() const noexcept {
    return Error_;
  }

  [[nodiscard]] Error &getError() noexcept {
    return Error_;
  }

  [[nodiscard]] explicit operator bool() const noexcept {
    return HasValue_;
  }

private:
  bool HasValue_ = false;
  T Value_{};
  Error Error_;
};

} // namespace basic
} // namespace veyra

#endif // VEYRA_BASIC_ERROR_H