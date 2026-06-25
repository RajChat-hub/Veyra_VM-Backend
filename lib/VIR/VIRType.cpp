//===--- VIRType.cpp - Veyra Intermediate Representation Types ------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public VIR type definitions for the Veyra compiler toolchain.
//
//===----------------------------------------------------------------------===//

#include "veyra/VIR/VIRType.h"

namespace veyra {
namespace vir {

const char *toString(VIRTypeKind kind) noexcept {
  switch (kind) {
  case VIRTypeKind::Invalid:
    return "invalid";
  case VIRTypeKind::Void:
    return "void";
  case VIRTypeKind::Bool:
    return "bool";
  case VIRTypeKind::I8:
    return "i8";
  case VIRTypeKind::I16:
    return "i16";
  case VIRTypeKind::I32:
    return "i32";
  case VIRTypeKind::I64:
    return "i64";
  case VIRTypeKind::U8:
    return "u8";
  case VIRTypeKind::U16:
    return "u16";
  case VIRTypeKind::U32:
    return "u32";
  case VIRTypeKind::U64:
    return "u64";
  case VIRTypeKind::F32:
    return "f32";
  case VIRTypeKind::F64:
    return "f64";
  case VIRTypeKind::Str:
    return "str";
  case VIRTypeKind::Pointer:
    return "ptr";
  case VIRTypeKind::Array:
    return "array";
  case VIRTypeKind::Function:
    return "func";
  case VIRTypeKind::Struct:
    return "struct";
  default:
    return "unknown";
  }
}

} // namespace vir
} // namespace veyra