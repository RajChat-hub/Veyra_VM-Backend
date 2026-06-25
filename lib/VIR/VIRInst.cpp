//===--- VIRInst.cpp - Veyra Intermediate Representation Instructions ------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// VIR instruction support implementation.
//
//===----------------------------------------------------------------------===//

#include "veyra/VIR/VIRInst.h"

namespace veyra {
namespace vir {

const char *toString(VIRInstKind kind) noexcept {
  switch (kind) {
  case VIRInstKind::Invalid:
    return "Invalid";

  case VIRInstKind::ConstInt:
    return "ConstInt";
  case VIRInstKind::ConstFloat:
    return "ConstFloat";
  case VIRInstKind::ConstBool:
    return "ConstBool";
  case VIRInstKind::ConstString:
    return "ConstString";
  case VIRInstKind::ConstNull:
    return "ConstNull";
  case VIRInstKind::Undef:
    return "Undef";
  case VIRInstKind::AggregateInit:
    return "AggregateInit";

  case VIRInstKind::Alloca:
    return "Alloca";
  case VIRInstKind::Load:
    return "Load";
  case VIRInstKind::Store:
    return "Store";
  case VIRInstKind::AddrOf:
    return "AddrOf";
  case VIRInstKind::GetElementPtr:
    return "GetElementPtr";
  case VIRInstKind::ExtractValue:
    return "ExtractValue";
  case VIRInstKind::InsertValue:
    return "InsertValue";

  case VIRInstKind::Add:
    return "Add";
  case VIRInstKind::Sub:
    return "Sub";
  case VIRInstKind::Mul:
    return "Mul";
  case VIRInstKind::Div:
    return "Div";
  case VIRInstKind::Mod:
    return "Mod";
  case VIRInstKind::Neg:
    return "Neg";

  case VIRInstKind::ICmpEQ:
    return "ICmpEQ";
  case VIRInstKind::ICmpNE:
    return "ICmpNE";
  case VIRInstKind::ICmpLT:
    return "ICmpLT";
  case VIRInstKind::ICmpLE:
    return "ICmpLE";
  case VIRInstKind::ICmpGT:
    return "ICmpGT";
  case VIRInstKind::ICmpGE:
    return "ICmpGE";

  case VIRInstKind::FCmpEQ:
    return "FCmpEQ";
  case VIRInstKind::FCmpNE:
    return "FCmpNE";
  case VIRInstKind::FCmpLT:
    return "FCmpLT";
  case VIRInstKind::FCmpLE:
    return "FCmpLE";
  case VIRInstKind::FCmpGT:
    return "FCmpGT";
  case VIRInstKind::FCmpGE:
    return "FCmpGE";

  case VIRInstKind::And:
    return "And";
  case VIRInstKind::Or:
    return "Or";
  case VIRInstKind::Xor:
    return "Xor";
  case VIRInstKind::Not:
    return "Not";
  case VIRInstKind::Shl:
    return "Shl";
  case VIRInstKind::Shr:
    return "Shr";

  case VIRInstKind::BitCast:
    return "BitCast";
  case VIRInstKind::IntCast:
    return "IntCast";
  case VIRInstKind::FloatCast:
    return "FloatCast";
  case VIRInstKind::PtrCast:
    return "PtrCast";
  case VIRInstKind::IntToFloat:
    return "IntToFloat";
  case VIRInstKind::FloatToInt:
    return "FloatToInt";
  case VIRInstKind::PtrToInt:
    return "PtrToInt";
  case VIRInstKind::IntToPtr:
    return "IntToPtr";

  case VIRInstKind::Call:
    return "Call";

  case VIRInstKind::Br:
    return "Br";
  case VIRInstKind::CondBr:
    return "CondBr";
  case VIRInstKind::Ret:
    return "Ret";
  case VIRInstKind::Unreachable:
    return "Unreachable";

  case VIRInstKind::Phi:
    return "Phi";

  case VIRInstKind::Copy:
    return "Copy";
  case VIRInstKind::Select:
    return "Select";
  }

  return "Invalid";
}

} // namespace vir
} // namespace veyra