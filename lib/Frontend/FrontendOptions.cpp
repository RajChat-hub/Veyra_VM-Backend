//===--- FrontendOptions.cpp - Veyra Frontend Option Structures ------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation of frontend-option structures for the Veyra compiler
// toolchain.
//
//===----------------------------------------------------------------------===//

#include "veyra/Frontend/FrontendOptions.h"

namespace veyra {
namespace frontend {

const char *toString(LanguageMode mode) noexcept {
  switch (mode) {
  case LanguageMode::Invalid:
    return "Invalid";
  case LanguageMode::Veyra:
    return "Veyra";
  case LanguageMode::VeyraModule:
    return "VeyraModule";
  case LanguageMode::VeyraScript:
    return "VeyraScript";
  }
  return "Invalid";
}

const char *toString(DiagnosticOutputKind kind) noexcept {
  switch (kind) {
  case DiagnosticOutputKind::Invalid:
    return "Invalid";
  case DiagnosticOutputKind::Text:
    return "Text";
  case DiagnosticOutputKind::ColoredText:
    return "ColoredText";
  case DiagnosticOutputKind::JSON:
    return "JSON";
  }
  return "Invalid";
}

const char *toString(FrontendOutputKind kind) noexcept {
  switch (kind) {
  case FrontendOutputKind::Invalid:
    return "Invalid";
  case FrontendOutputKind::None:
    return "None";
  case FrontendOutputKind::Tokens:
    return "Tokens";
  case FrontendOutputKind::AST:
    return "AST";
  case FrontendOutputKind::VIR:
    return "VIR";
  case FrontendOutputKind::LLVMIR:
    return "LLVMIR";
  case FrontendOutputKind::Assembly:
    return "Assembly";
  case FrontendOutputKind::Object:
    return "Object";
  case FrontendOutputKind::Executable:
    return "Executable";
  }
  return "Invalid";
}

} // namespace frontend
} // namespace veyra