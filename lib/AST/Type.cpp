//===--- Type.cpp - Veyra Type AST Nodes ----------------------------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation unit for type AST node support in the Veyra compiler
// toolchain. This file provides builtin type naming, builtin keyword
// classification, and the stable implementation anchor for future out-of-line
// type behavior used by parsing, semantic analysis, diagnostics, type
// checking, and later VIR lowering.
//
//===----------------------------------------------------------------------===//

#include "veyra/AST/Type.h"

namespace veyra {
namespace ast {

const char *toString(BuiltinTypeKind kind) noexcept {
  switch (kind) {
    case BuiltinTypeKind::Invalid:
      return "Invalid";

    case BuiltinTypeKind::Void:
      return "Void";
    case BuiltinTypeKind::Bool:
      return "Bool";

    case BuiltinTypeKind::I8:
      return "I8";
    case BuiltinTypeKind::I16:
      return "I16";
    case BuiltinTypeKind::I32:
      return "I32";
    case BuiltinTypeKind::I64:
      return "I64";

    case BuiltinTypeKind::U8:
      return "U8";
    case BuiltinTypeKind::U16:
      return "U16";
    case BuiltinTypeKind::U32:
      return "U32";
    case BuiltinTypeKind::U64:
      return "U64";

    case BuiltinTypeKind::F32:
      return "F32";
    case BuiltinTypeKind::F64:
      return "F64";

    case BuiltinTypeKind::Str:
      return "Str";
  }

  return "Invalid";
}

BuiltinTypeKind builtinTypeFromKeyword(basic::StringRef text) noexcept {
  if (text == "void") {
    return BuiltinTypeKind::Void;
  }
  if (text == "bool") {
    return BuiltinTypeKind::Bool;
  }

  if (text == "i8") {
    return BuiltinTypeKind::I8;
  }
  if (text == "i16") {
    return BuiltinTypeKind::I16;
  }
  if (text == "i32") {
    return BuiltinTypeKind::I32;
  }
  if (text == "i64") {
    return BuiltinTypeKind::I64;
  }

  if (text == "u8") {
    return BuiltinTypeKind::U8;
  }
  if (text == "u16") {
    return BuiltinTypeKind::U16;
  }
  if (text == "u32") {
    return BuiltinTypeKind::U32;
  }
  if (text == "u64") {
    return BuiltinTypeKind::U64;
  }

  if (text == "f32") {
    return BuiltinTypeKind::F32;
  }
  if (text == "f64") {
    return BuiltinTypeKind::F64;
  }

  if (text == "str") {
    return BuiltinTypeKind::Str;
  }

  return BuiltinTypeKind::Invalid;
}

// Intentionally minimal for v0.1.
//
// Most type node operations are currently implemented inline in Type.h to keep
// the first commercial-grade AST layer simple, explicit, and easy to audit
// while the parser/sema/type-system surface is still stabilizing.
//
// Future out-of-line logic that naturally belongs here includes:
//
//   - type pretty-print helpers
//   - function-type signature formatting
//   - structural type comparison helpers
//   - builtin type property queries
//   - pointer/array decomposition helpers
//   - semantic convenience predicates
//   - AST dumping support hooks
//   - VIR lowering preclassification helpers

} // namespace ast
} // namespace veyra