//===--- VIRVerifier.cpp - Veyra Intermediate Representation Verifier ------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// VIR structural verification implementation.
//
//===----------------------------------------------------------------------===//

#include "veyra/VIR/VIRVerifier.h"

#include <sstream>

namespace veyra {
namespace vir {

//===----------------------------------------------------------------------===//
// Severity helpers
//===----------------------------------------------------------------------===//

const char *toString(VIRVerifySeverity severity) noexcept {
  switch (severity) {
  case VIRVerifySeverity::Note:
    return "note";
  case VIRVerifySeverity::Warning:
    return "warning";
  case VIRVerifySeverity::Error:
    return "error";
  default:
    return "unknown";
  }
}

//===----------------------------------------------------------------------===//
// Public verification entry points
//===----------------------------------------------------------------------===//

VIRVerifyResult VIRVerifier::verifyModule(const VIRModule &module) {
  clear();
  verifyModuleImpl(module);
  return LastResult_;
}

VIRVerifyResult VIRVerifier::verifyFunction(const VIRFunction &function) {
  clear();
  verifyFunctionImpl(function);
  return LastResult_;
}

VIRVerifyResult VIRVerifier::verifyBlock(const VIRBasicBlock &block) {
  clear();
  verifyBlockImpl(block);
  return LastResult_;
}

VIRVerifyResult VIRVerifier::verifyInst(const VIRInst &inst) {
  clear();
  verifyInstImpl(inst);
  return LastResult_;
}

VIRVerifyResult VIRVerifier::verifyType(const VIRType &type) {
  clear();
  verifyTypeImpl(type);
  return LastResult_;
}

VIRVerifyResult VIRVerifier::verifyValue(const VIRValue &value) {
  clear();
  verifyValueImpl(value);
  return LastResult_;
}

//===----------------------------------------------------------------------===//
// Internal verification
//===----------------------------------------------------------------------===//

void VIRVerifier::verifyModuleImpl(const VIRModule &module) {
  if (!module.hasModuleName()) {
    reportWarning("VIR module has no module name.");
  }

  for (std::size_t i = 0; i < module.getStructTypeCount(); ++i) {
    const VIRStructType *type = module.getStructType(i);
    if (type == nullptr) {
      reportError("VIR module contains a null struct type entry.");
      continue;
    }
    if (!type->isValid()) {
      reportError("invalid struct type in module");
    }
  }

  for (std::size_t i = 0; i < module.getFunctionCount(); ++i) {
    const VIRFunction *function = module.getFunction(i);
    if (function == nullptr) {
      reportError("VIR module contains a null function entry.");
      continue;
    }
    verifyFunctionImpl(*function);
  }

  for (std::size_t i = 0; i < module.getGlobalCount(); ++i) {
    const VIRGlobal *global = module.getGlobal(i);
    if (global == nullptr) {
      reportError("VIR module contains a null global entry.");
    }
  }
}

void VIRVerifier::verifyFunctionImpl(const VIRFunction &function) {
  if (!function.hasName()) {
    reportError("VIR function is missing a name.");
  }

  if (function.getLinkage() == VIRLinkageKind::Invalid) {
    reportError("VIR function has invalid linkage.");
  }

  if (!function.hasReturnType()) {
    reportError("VIR function is missing a return type.");
  } else {
    verifyTypeImpl(*function.getReturnType());
  }

  verifyFunctionParams(function);
  verifyFunctionBlocks(function);

  if (function.isDeclaration() && function.hasBlocks()) {
    reportError("VIR declaration function must not contain basic blocks.");
  }

  if (function.isDefinition() && !function.hasBlocks()) {
    reportWarning("VIR definition function has no basic blocks.");
  }
}

void VIRVerifier::verifyBlockImpl(const VIRBasicBlock &block) {
  if (!block.hasName()) {
    reportError("VIR basic block is missing a name.");
  }

  verifyBlockInstructions(block);

  if (block.hasTerminator()) {
    const VIRInst *last = block.getLastInstruction();
    if (last == nullptr) {
      reportError("VIR basic block claims to have a terminator but has no instructions.");
    } else if (!last->isTerminator()) {
      reportError("VIR basic block terminator flag is set but last instruction is not a terminator.");
    }
  } else {
    const VIRInst *last = block.getLastInstruction();
    if (last != nullptr && last->isTerminator()) {
      reportWarning("VIR basic block ends with a terminator but HasTerminator flag is false.");
    }
  }
}

void VIRVerifier::verifyInstImpl(const VIRInst &inst) {
  if (!inst.isValid()) {
    reportError("VIR instruction has invalid kind.");
    return;
  }

  if (requiresResultType(inst.getKind()) && inst.getResultType() == nullptr) {
    reportError("VIR instruction requires a result type but none is present.");
  }

  if (inst.getResultType() != nullptr) {
    verifyTypeImpl(*inst.getResultType());

    if (!allowsVoidResult(inst.getKind()) && inst.getResultType()->isVoidType() &&
        !inst.isTerminator()) {
      reportWarning("Non-terminator VIR instruction has void result type.");
    }
  }

  verifyInstOperands(inst);

  if (isBranchKind(inst.getKind())) {
    if (!inst.hasTrueTarget()) {
      reportError("Branch-like VIR instruction is missing its primary target.");
    }
    if (inst.getKind() == VIRInstKind::CondBr && !inst.hasFalseTarget()) {
      reportError("Conditional branch VIR instruction is missing its false target.");
    }
    if (inst.getKind() == VIRInstKind::Br && inst.hasFalseTarget()) {
      reportWarning("Unconditional branch VIR instruction has an unexpected false target.");
    }
  }

  if (inst.getKind() == VIRInstKind::Ret) {
    if (inst.getOperandCount() > 1) {
      reportError("Return VIR instruction must not have more than one operand.");
    }
  }

  if (inst.getKind() == VIRInstKind::CondBr && inst.getOperandCount() != 1) {
    reportError("Conditional branch VIR instruction must have exactly one condition operand.");
  }

  if (inst.getKind() == VIRInstKind::Br && inst.getOperandCount() != 0) {
    reportWarning("Unconditional branch VIR instruction usually should not carry operands.");
  }
}

void VIRVerifier::verifyTypeImpl(const VIRType &type) {
  if (!type.isValid()) {
    reportError("VIR type is invalid.");
    return;
  }

  if (type.isPointerType()) {
    if (type.getPointeeType() == nullptr) {
      reportError("Pointer VIR type is missing a pointee type.");
    } else {
      verifyTypeImpl(*type.getPointeeType());
    }
  }

  if (type.isArrayType()) {
    if (type.getElementType() == nullptr) {
      reportError("Array VIR type is missing an element type.");
    } else {
      verifyTypeImpl(*type.getElementType());
    }

    if (type.getElementCount() == 0) {
      reportWarning("Array VIR type has zero elements.");
    }
  }

  if (type.isFunctionType()) {
    verifyFunctionSignature(type);
  }

  if (type.isStructType()) {
    if (!type.hasName()) {
      reportWarning("Struct VIR type has no name.");
    }
    verifyStructFields(type);
  }
}

void VIRVerifier::verifyValueImpl(const VIRValue &value) {
  if (value.getKind() == VIRValueKind::Invalid) {
    reportError("VIR value has invalid kind.");
    return;
  }

  if (!value.hasType()) {
    reportError("VIR value is missing a type.");
    return;
  }

  verifyTypeImpl(*value.getType());

  if (value.isInstructionResult() && !value.hasDefiningInst()) {
    reportWarning("Instruction-result VIR value has no defining instruction.");
  }

  if (value.isConstant() && !value.hasLiteralText() &&
      value.getKind() != VIRValueKind::ConstNull &&
      value.getKind() != VIRValueKind::Undef) {
    reportWarning("Constant VIR value is missing literal text.");
  }
}

//===----------------------------------------------------------------------===//
// Fine-grained verification helpers
//===----------------------------------------------------------------------===//

void VIRVerifier::verifyFunctionParams(const VIRFunction &function) {
  for (std::size_t i = 0; i < function.getParamCount(); ++i) {
    const VIRFunctionParam *param = function.getParam(i);
    if (param == nullptr) {
      reportError("VIR function contains a null parameter entry.");
      continue;
    }

    if (!param->hasName()) {
      reportError("VIR function parameter is missing a name.");
    }

    if (!param->hasType()) {
      reportError("VIR function parameter is missing a type.");
      continue;
    }

    verifyTypeImpl(*param->getType());
  }
}

void VIRVerifier::verifyFunctionBlocks(const VIRFunction &function) {
  bool sawTerminatorAtEnd = false;

  for (std::size_t i = 0; i < function.getBlockCount(); ++i) {
    const VIRBasicBlock *block = function.getBlock(i);
    if (block == nullptr) {
      reportError("VIR function contains a null basic block entry.");
      continue;
    }

    verifyBlockImpl(*block);

    if (i + 1 == function.getBlockCount()) {
      const VIRInst *lastInst = block->getLastInstruction();
      sawTerminatorAtEnd = (lastInst != nullptr && lastInst->isTerminator());
    }
  }

  if (function.hasBlocks() && !sawTerminatorAtEnd && function.isDefinition()) {
    reportWarning("Last basic block of VIR function does not end in a terminator.");
  }
}

void VIRVerifier::verifyBlockInstructions(const VIRBasicBlock &block) {
  bool foundTerminator = false;

  for (std::size_t i = 0; i < block.getInstructionCount(); ++i) {
    const VIRInst *inst = block.getInstruction(i);
    if (inst == nullptr) {
      reportError("VIR basic block contains a null instruction entry.");
      continue;
    }

    verifyInstImpl(*inst);

    if (inst->isTerminator()) {
      if (foundTerminator) {
        reportError("VIR basic block contains multiple terminator instructions.");
      }
      foundTerminator = true;

      if (i + 1 != block.getInstructionCount()) {
        reportError("VIR terminator instruction must be the last instruction in a basic block.");
      }
    }
  }
}

void VIRVerifier::verifyInstOperands(const VIRInst &inst) {
  for (std::size_t i = 0; i < inst.getOperandCount(); ++i) {
    const VIRInstOperand *operand = inst.getOperand(i);
    if (operand == nullptr) {
      reportError("VIR instruction contains a null operand entry.");
      continue;
    }

    if (!operand->isValid()) {
      reportError("VIR instruction contains an invalid operand.");
      continue;
    }

    const VIRValue *value = operand->getValue();
    if (value == nullptr) {
      reportError("VIR instruction operand has null value.");
      continue;
    }

    verifyValueImpl(*value);
  }

  switch (inst.getKind()) {
  case VIRInstKind::Neg:
  case VIRInstKind::Not:
  case VIRInstKind::Load:
  case VIRInstKind::AddrOf:
  case VIRInstKind::Ret:
    if (inst.getKind() != VIRInstKind::Ret && inst.getOperandCount() != 1) {
      reportError("Unary-style VIR instruction must have exactly one operand.");
    }
    break;

  case VIRInstKind::Store:
  case VIRInstKind::Add:
  case VIRInstKind::Sub:
  case VIRInstKind::Mul:
  case VIRInstKind::Div:
  case VIRInstKind::Mod:
  case VIRInstKind::And:
  case VIRInstKind::Or:
  case VIRInstKind::Xor:
  case VIRInstKind::Shl:
  case VIRInstKind::Shr:
  case VIRInstKind::ICmpEQ:
  case VIRInstKind::ICmpNE:
  case VIRInstKind::ICmpLT:
  case VIRInstKind::ICmpLE:
  case VIRInstKind::ICmpGT:
  case VIRInstKind::ICmpGE:
  case VIRInstKind::FCmpEQ:
  case VIRInstKind::FCmpNE:
  case VIRInstKind::FCmpLT:
  case VIRInstKind::FCmpLE:
  case VIRInstKind::FCmpGT:
  case VIRInstKind::FCmpGE:
  case VIRInstKind::BitCast:
  case VIRInstKind::IntCast:
  case VIRInstKind::FloatCast:
  case VIRInstKind::PtrCast:
  case VIRInstKind::IntToFloat:
  case VIRInstKind::FloatToInt:
  case VIRInstKind::PtrToInt:
  case VIRInstKind::IntToPtr:
    if (inst.getKind() == VIRInstKind::Store) {
      if (inst.getOperandCount() != 2) {
        reportError("Store VIR instruction must have exactly two operands.");
      }
    } else if (inst.isCompareInst() || inst.isArithmeticInst() ||
               inst.getKind() == VIRInstKind::And ||
               inst.getKind() == VIRInstKind::Or ||
               inst.getKind() == VIRInstKind::Xor ||
               inst.getKind() == VIRInstKind::Shl ||
               inst.getKind() == VIRInstKind::Shr) {
      if (inst.getOperandCount() != 2) {
        reportError("Binary VIR instruction must have exactly two operands.");
      }
    } else {
      if (inst.getOperandCount() != 1) {
        reportError("Cast-like VIR instruction must have exactly one operand.");
      }
    }
    break;

  default:
    break;
  }
}

void VIRVerifier::verifyFunctionSignature(const VIRType &type) {
  const VIRFunctionSignature &sig = type.getFunctionSignature();

  if (!sig.hasReturnType()) {
    reportError("Function VIR type is missing a return type.");
  } else {
    verifyTypeImpl(*sig.getReturnType());
  }

  for (std::size_t i = 0; i < sig.getParamCount(); ++i) {
    const VIRType *paramType = sig.getParamType(i);
    if (paramType == nullptr) {
      reportError("Function VIR type contains a null parameter type.");
      continue;
    }
    verifyTypeImpl(*paramType);
  }
}

void VIRVerifier::verifyStructFields(const VIRType &type) {
  for (std::size_t i = 0; i < type.getStructFieldCount(); ++i) {
    const VIRStructField *field = type.getStructField(i);
    if (field == nullptr) {
      reportError("Struct VIR type contains a null field entry.");
      continue;
    }

    if (!field->isValid()) {
      reportError("Struct VIR type contains an invalid field.");
      continue;
    }

    verifyTypeImpl(*field->getType());
  }
}

//===----------------------------------------------------------------------===//
// Classification helpers
//===----------------------------------------------------------------------===//

bool VIRVerifier::isTerminatorKind(VIRInstKind kind) const noexcept {
  switch (kind) {
  case VIRInstKind::Br:
  case VIRInstKind::CondBr:
  case VIRInstKind::Ret:
  case VIRInstKind::Unreachable:
    return true;
  default:
    return false;
  }
}

bool VIRVerifier::isBranchKind(VIRInstKind kind) const noexcept {
  return kind == VIRInstKind::Br || kind == VIRInstKind::CondBr;
}

bool VIRVerifier::requiresResultType(VIRInstKind kind) const noexcept {
  switch (kind) {
  case VIRInstKind::Store:
  case VIRInstKind::Br:
  case VIRInstKind::CondBr:
  case VIRInstKind::Ret:
  case VIRInstKind::Unreachable:
    return false;
  default:
    return true;
  }
}

bool VIRVerifier::allowsVoidResult(VIRInstKind kind) const noexcept {
  return isTerminatorKind(kind) || kind == VIRInstKind::Store;
}

//===----------------------------------------------------------------------===//
// Reporting helpers
//===----------------------------------------------------------------------===//

void VIRVerifier::reportError(basic::StringRef message) {
  LastResult_.addError(message);
}

void VIRVerifier::reportWarning(basic::StringRef message) {
  LastResult_.addWarning(message);
}

void VIRVerifier::reportNote(basic::StringRef message) {
  LastResult_.addNote(message);
}

} // namespace vir
} // namespace veyra