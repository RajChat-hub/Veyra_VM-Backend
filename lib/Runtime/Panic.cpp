//===--- Panic.cpp - Veyra Runtime Panic Interfaces ------------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Runtime panic support implementation for the Veyra compiler toolchain.
//
//===----------------------------------------------------------------------===//

#include "veyra/Runtime/Panic.h"

namespace veyra {
namespace runtime {

//===----------------------------------------------------------------------===//
// Panic kind
//===----------------------------------------------------------------------===//

const char *toString(PanicKind kind) noexcept {
  switch (kind) {
  case PanicKind::Invalid:
    return "Invalid";
  case PanicKind::Generic:
    return "Generic";
  case PanicKind::AssertionFailed:
    return "AssertionFailed";
  case PanicKind::Unreachable:
    return "Unreachable";
  case PanicKind::NullDereference:
    return "NullDereference";
  case PanicKind::IndexOutOfBounds:
    return "IndexOutOfBounds";
  case PanicKind::SliceOutOfBounds:
    return "SliceOutOfBounds";
  case PanicKind::DivisionByZero:
    return "DivisionByZero";
  case PanicKind::ArithmeticOverflow:
    return "ArithmeticOverflow";
  case PanicKind::InvalidCast:
    return "InvalidCast";
  case PanicKind::InvalidState:
    return "InvalidState";
  case PanicKind::AllocationFailure:
    return "AllocationFailure";
  case PanicKind::NotImplemented:
    return "NotImplemented";
  case PanicKind::User:
    return "User";
  default:
    return "Unknown";
  }
}

//===----------------------------------------------------------------------===//
// Panic severity
//===----------------------------------------------------------------------===//

const char *toString(PanicSeverity severity) noexcept {
  switch (severity) {
  case PanicSeverity::Invalid:
    return "Invalid";
  case PanicSeverity::Recoverable:
    return "Recoverable";
  case PanicSeverity::Fatal:
    return "Fatal";
  default:
    return "Unknown";
  }
}

//===----------------------------------------------------------------------===//
// Panic action
//===----------------------------------------------------------------------===//

const char *toString(PanicAction action) noexcept {
  switch (action) {
  case PanicAction::Invalid:
    return "Invalid";
  case PanicAction::Ignore:
    return "Ignore";
  case PanicAction::Report:
    return "Report";
  case PanicAction::Abort:
    return "Abort";
  case PanicAction::Trap:
    return "Trap";
  case PanicAction::ThrowLike:
    return "ThrowLike";
  case PanicAction::Custom:
    return "Custom";
  default:
    return "Unknown";
  }
}

} // namespace runtime
} // namespace veyra