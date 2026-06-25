//===--- Reflection.cpp - Veyra Runtime Reflection Interfaces --------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Runtime reflection support implementation for the Veyra compiler toolchain.
//
//===----------------------------------------------------------------------===//

#include "veyra/Runtime/Reflection.h"

namespace veyra {
namespace runtime {

const char *toString(ReflectionKind kind) noexcept {
  switch (kind) {
  case ReflectionKind::Invalid:
    return "invalid";
  case ReflectionKind::PrimitiveType:
    return "primitive-type";
  case ReflectionKind::StructType:
    return "struct-type";
  case ReflectionKind::EnumType:
    return "enum-type";
  case ReflectionKind::FunctionType:
    return "function-type";
  case ReflectionKind::Module:
    return "module";
  case ReflectionKind::Field:
    return "field";
  case ReflectionKind::Param:
    return "param";
  case ReflectionKind::Function:
    return "function";
  case ReflectionKind::Global:
    return "global";
  case ReflectionKind::Alias:
    return "alias";
  default:
    return "unknown";
  }
}

const char *toString(ReflectionVisibility visibility) noexcept {
  switch (visibility) {
  case ReflectionVisibility::Invalid:
    return "invalid";
  case ReflectionVisibility::Private:
    return "private";
  case ReflectionVisibility::Internal:
    return "internal";
  case ReflectionVisibility::Public:
    return "public";
  case ReflectionVisibility::Exported:
    return "exported";
  default:
    return "unknown";
  }
}

} // namespace runtime
} // namespace veyra