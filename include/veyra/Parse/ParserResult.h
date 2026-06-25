//===--- ParserResult.h - Veyra Parser Result Utilities -------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public parser-result declarations for the Veyra compiler toolchain. This
// subsystem provides lightweight, header-only parser result wrappers used by
// recursive-descent parsing routines to represent successful parses, empty
// parses, and error-bearing parses without forcing immediate hard failure of
// the entire parse pipeline.
//
// Compatibility note:
// This implementation intentionally supports both styles:
//
// - modern style:
// success(), empty(), error(), isSuccess(), take()
//
// - legacy/parser-call-site style:
// failure(), hasValue(), takeValue()
//
// That keeps ParseDecl.cpp and similar parser files building without forcing
// a large immediate rewrite.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_PARSE_PARSERRESULT_H
#define VEYRA_PARSE_PARSERRESULT_H

#include "veyra/Basic/SourceLocation.h"

#include <memory>
#include <utility>

namespace veyra {
namespace parse {

enum class ParseResultStatus : unsigned char {
Empty = 0,
Success,
Error
};

[[nodiscard]] inline const char *toString(ParseResultStatus status) noexcept {
switch (status) {
case ParseResultStatus::Empty:
return "Empty";
case ParseResultStatus::Success:
return "Success";
case ParseResultStatus::Error:
return "Error";
default:
return "Unknown";
}
}

template <typename T>
class ParserResult final {
public:
using element_type = T;
using pointer = std::unique_ptr<T>;

ParserResult() noexcept = default;

explicit ParserResult(pointer value) noexcept
: Status_(value ? ParseResultStatus::Success : ParseResultStatus::Empty),
Value_(std::move(value)),
ErrorLocation_() {}

ParserResult(ParseResultStatus status,
basic::SourceLocation error_location = {}) noexcept
: Status_(status),
Value_(),
ErrorLocation_(error_location) {}

ParserResult(const ParserResult &) = delete;
ParserResult &operator=(const ParserResult &) = delete;

ParserResult(ParserResult &&) noexcept = default;
ParserResult &operator=(ParserResult &&) noexcept = default;

~ParserResult() = default;

// -----------------------------------------------------------------------
// Factory helpers
// -----------------------------------------------------------------------

[[nodiscard]] static ParserResult success(pointer value) noexcept {
return ParserResult(std::move(value));
}

[[nodiscard]] static ParserResult empty() noexcept {
return ParserResult(ParseResultStatus::Empty);
}

[[nodiscard]] static ParserResult error(
basic::SourceLocation location = {}) noexcept {
return ParserResult(ParseResultStatus::Error, location);
}

// Legacy compatibility:
[[nodiscard]] static ParserResult failure(
basic::SourceLocation location = {}) noexcept {
return ParserResult(ParseResultStatus::Error, location);
}

// -----------------------------------------------------------------------
// State queries
// -----------------------------------------------------------------------

[[nodiscard]] ParseResultStatus getStatus() const noexcept {
return Status_;
}

[[nodiscard]] bool isSuccess() const noexcept {
return Status_ == ParseResultStatus::Success && Value_ != nullptr;
}

[[nodiscard]] bool isEmpty() const noexcept {
return Status_ == ParseResultStatus::Empty;
}

[[nodiscard]] bool isError() const noexcept {
return Status_ == ParseResultStatus::Error;
}

// Legacy compatibility:
[[nodiscard]] bool hasValue() const noexcept {
return isSuccess();
}

[[nodiscard]] bool hasError() const noexcept {
return isError();
}

[[nodiscard]] explicit operator bool() const noexcept {
return isSuccess();
}

	
// -----------------------------------------------------------------------
// Value access
// -----------------------------------------------------------------------

[[nodiscard]] const T *get() const noexcept {
return Value_.get();
}

[[nodiscard]] T *get() noexcept {
return Value_.get();
}

[[nodiscard]] const T &operator*() const noexcept {
return *Value_;
}

[[nodiscard]] T &operator*() noexcept {
return *Value_;
}

[[nodiscard]] const T *operator->() const noexcept {
return Value_.get();
}

[[nodiscard]] T *operator->() noexcept {
return Value_.get();
}

[[nodiscard]] const pointer &getPtr() const noexcept {
return Value_;
}

[[nodiscard]] pointer &getPtr() noexcept {
return Value_;
}

[[nodiscard]] const pointer &getValue() const noexcept {
return Value_;
}

[[nodiscard]] pointer &getValue() noexcept {
return Value_;
}

[[nodiscard]] pointer take() noexcept {
if (Status_ == ParseResultStatus::Success) {
Status_ = ParseResultStatus::Empty;
}
return std::move(Value_);
}

// Legacy compatibility:
[[nodiscard]] pointer takeValue() noexcept {
return take();
}

// -----------------------------------------------------------------------
// Mutation
// -----------------------------------------------------------------------

void reset() noexcept {
Value_.reset();
Status_ = ParseResultStatus::Empty;
ErrorLocation_ = basic::SourceLocation();
}

void setValue(pointer value) noexcept {
Value_ = std::move(value);
Status_ = Value_ ? ParseResultStatus::Success : ParseResultStatus::Empty;
if (Status_ != ParseResultStatus::Error) {
ErrorLocation_ = basic::SourceLocation();
}
}

void setError(basic::SourceLocation location = {}) noexcept {
Value_.reset();
Status_ = ParseResultStatus::Error;
ErrorLocation_ = location;
}

[[nodiscard]] basic::SourceLocation getErrorLocation() const noexcept {
return ErrorLocation_;
}

private:
ParseResultStatus Status_ = ParseResultStatus::Empty;
pointer Value_;
basic::SourceLocation ErrorLocation_;
};

template <typename T>
[[nodiscard]] inline ParserResult<T>
makeParserSuccess(std::unique_ptr<T> value) noexcept {
return ParserResult<T>::success(std::move(value));
}

template <typename T>
[[nodiscard]] inline ParserResult<T>
makeParserEmpty() noexcept {
return ParserResult<T>::empty();
}

template <typename T>
[[nodiscard]] inline ParserResult<T>
makeParserError(basic::SourceLocation location = {}) noexcept {
return ParserResult<T>::error(location);
}

} // namespace parse
} // namespace veyra

#endif // VEYRA_PARSE_PARSERRESULT_H