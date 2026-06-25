//===--- VIRValue.cpp - Veyra Intermediate Representation Values ----------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation of VIR value helpers for the Veyra compiler toolchain.
//
//===----------------------------------------------------------------------===//

#include "veyra/VIR/VIRValue.h"

namespace veyra {
namespace vir {

const char *toString(VIRValueKind kind) noexcept {
  switch (kind) {
  case VIRValueKind::Invalid:
    return "invalid";

  case VIRValueKind::ConstInt:
    return "const-int";
  case VIRValueKind::ConstFloat:
    return "const-float";
  case VIRValueKind::ConstBool:
    return "const-bool";
  case VIRValueKind::ConstString:
    return "const-string";
  case VIRValueKind::ConstNull:
    return "const-null";
  case VIRValueKind::Undef:
    return "undef";

  case VIRValueKind::FunctionParam:
    return "function-param";
  case VIRValueKind::Global:
    return "global";
  case VIRValueKind::Local:
    return "local";
  case VIRValueKind::Temporary:
    return "temporary";

  case VIRValueKind::InstructionResult:
    return "instruction-result";
  }

  return "unknown";
}

} // namespace vir
} // namespace veyra