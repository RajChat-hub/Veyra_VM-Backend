//===--- Attribute.cpp - Veyra AST Attribute Model ------------------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation unit for AST attribute support in the Veyra compiler
// toolchain. This file provides attribute kind naming, attribute-name
// classification, and the stable implementation anchor for future out-of-line
// attribute behavior used by parsing, semantic analysis, diagnostics, and
// later code generation / VIR lowering.
//
//===----------------------------------------------------------------------===//

#include "veyra/AST/Attribute.h"

namespace veyra {
namespace ast {

const char *toString(AttributeKind kind) noexcept {
  switch (kind) {
    case AttributeKind::Invalid:
      return "Invalid";

    case AttributeKind::Extern:
      return "Extern";
    case AttributeKind::Inline:
      return "Inline";
    case AttributeKind::NoInline:
      return "NoInline";
    case AttributeKind::Export:
      return "Export";
    case AttributeKind::Import:
      return "Import";

    case AttributeKind::Deprecated:
      return "Deprecated";
    case AttributeKind::Unused:
      return "Unused";
    case AttributeKind::MaybeUnused:
      return "MaybeUnused";

    case AttributeKind::NoReturn:
      return "NoReturn";

    case AttributeKind::Custom:
      return "Custom";
  }

  return "Invalid";
}

AttributeKind classifyAttributeName(basic::StringRef text) noexcept {
  if (text.empty()) {
    return AttributeKind::Invalid;
  }

  if (text == "extern") {
    return AttributeKind::Extern;
  }
  if (text == "inline") {
    return AttributeKind::Inline;
  }
  if (text == "noinline") {
    return AttributeKind::NoInline;
  }
  if (text == "export") {
    return AttributeKind::Export;
  }
  if (text == "import") {
    return AttributeKind::Import;
  }

  if (text == "deprecated") {
    return AttributeKind::Deprecated;
  }
  if (text == "unused") {
    return AttributeKind::Unused;
  }
  if (text == "maybe_unused") {
    return AttributeKind::MaybeUnused;
  }

  if (text == "noreturn") {
    return AttributeKind::NoReturn;
  }

  return AttributeKind::Custom;
}

// Intentionally minimal for v0.1.
//
// Most attribute container operations are currently implemented inline in
// Attribute.h to keep the first commercial-grade attribute layer simple,
// explicit, and easy to audit while user-visible attribute grammar is still
// deferred and the parser/sema/codegen surface is stabilizing.
//
// Future out-of-line logic that naturally belongs here includes:
//
//   - attribute pretty-print helpers
//   - duplicate/conflicting attribute validation
//   - argument decoding helpers
//   - semantic applicability checks by AST node kind
//   - codegen lowering classification helpers
//   - AST dump support hooks

} // namespace ast
} // namespace veyra