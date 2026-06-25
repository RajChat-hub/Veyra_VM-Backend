//===--- VIRBuilder.cpp - Veyra Intermediate Representation Builder ---------===//
//
// This file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// VIR builder implementation.
//
// Note:
//   This implementation follows the exact public API exposed by VIRBuilder.h.
//   It assumes the surrounding VIR headers are aligned consistently.
//   In particular, VIRInst.h should agree with VIRBlock.h / VIRBasicBlock
//   naming for parent/branch target block pointers.
//
//===----------------------------------------------------------------------===//

#include "veyra/VIR/VIRBuilder.h"

#include <utility>

namespace veyra {
namespace vir {

namespace {

[[nodiscard]] bool isIntegerConstKind(VIRValueKind kind) noexcept {
  switch (kind) {
  case VIRValueKind::ConstInt:
    return true;
  default:
    return false;
  }
}

[[nodiscard]] bool isFloatConstKind(VIRValueKind kind) noexcept {
  switch (kind) {
  case VIRValueKind::ConstFloat:
    return true;
  default:
    return false;
  }
}

} // namespace

//===----------------------------------------------------------------------===//
// Module-level creation
//===----------------------------------------------------------------------===//

VIRFunction *VIRBuilder::createFunction(basic::StringRef name,
                                        VIRType *returnType,
                                        VIRLinkageKind linkage,
                                        bool isDeclaration) {
  if (Module_ == nullptr || returnType == nullptr) {
    return nullptr;
  }

  auto function = std::make_unique<VIRFunction>(name, returnType);
  function->setLinkage(linkage);
  function->setDeclaration(isDeclaration);

  VIRFunction *raw = function.get();
  Module_->addFunction(std::move(function));
  return raw;
}

VIRBasicBlock *VIRBuilder::createBlock(basic::StringRef name) {
  if (CurrentFunction_ == nullptr) {
    return nullptr;
  }
  return createBlock(CurrentFunction_, name);
}

VIRBasicBlock *VIRBuilder::createBlock(VIRFunction *function,
                                       basic::StringRef name) {
  if (function == nullptr) {
    return nullptr;
  }

  auto block = std::make_unique<VIRBasicBlock>(name);
  VIRBasicBlock *raw = block.get();
  function->addBlock(std::move(block));
  return raw;
}

VIRType *VIRBuilder::createType(VIRTypeKind kind) {
  auto type = std::make_unique<VIRType>(kind);
  VIRType *raw = type.get();
  OwnedTypes_.push_back(std::move(type));
  return raw;
}

VIRType *VIRBuilder::createNamedType(VIRTypeKind kind,
                                     basic::StringRef name) {
  auto type = std::make_unique<VIRType>(kind, name);
  VIRType *raw = type.get();
  OwnedTypes_.push_back(std::move(type));
  return raw;
}

VIRType *VIRBuilder::createPointerType(VIRType *pointeeType) {
  if (pointeeType == nullptr) {
    return nullptr;
  }

  VIRType *type = createType(VIRTypeKind::Pointer);
  if (type != nullptr) {
    type->setPointeeType(pointeeType);
  }
  return type;
}

VIRType *VIRBuilder::createArrayType(VIRType *elementType,
                                     std::uint64_t elementCount) {
  if (elementType == nullptr) {
    return nullptr;
  }

  VIRType *type = createType(VIRTypeKind::Array);
  if (type != nullptr) {
    type->setElementType(elementType);
    type->setElementCount(elementCount);
  }
  return type;
}

VIRType *VIRBuilder::createFunctionType(const VIRFunctionSignature &signature) {
  if (!signature.hasReturnType()) {
    return nullptr;
  }

  VIRType *type = createType(VIRTypeKind::Function);
  if (type != nullptr) {
    type->setFunctionSignature(signature);
  }
  return type;
}

VIRType *VIRBuilder::createStructType(basic::StringRef name) {
  VIRType *type = createNamedType(VIRTypeKind::Struct, name);
  if (type == nullptr) {
    return nullptr;
  }

  if (Module_ != nullptr) {
    // The public module API has a dedicated VIRStructType bucket, but the
    // current VIRType model stores struct payloads directly in VIRType.
    // This builder therefore only creates the VIRType object here.
  }

  return type;
}

VIRValue *VIRBuilder::createValue(VIRValueKind kind,
                                  VIRType *type) {
  if (type == nullptr) {
    return nullptr;
  }

  auto value = std::make_unique<VIRValue>(kind, type);
  VIRValue *raw = value.get();
  OwnedValues_.push_back(std::move(value));
  return raw;
}

VIRValue *VIRBuilder::createValue(VIRValueKind kind,
                                  VIRType *type,
                                  basic::StringRef name) {
  if (type == nullptr) {
    return nullptr;
  }

  auto value = std::make_unique<VIRValue>(kind, type, name);
  VIRValue *raw = value.get();
  OwnedValues_.push_back(std::move(value));
  return raw;
}

VIRValue *VIRBuilder::createConstant(VIRValueKind kind,
                                     VIRType *type,
                                     basic::StringRef literalText) {
  VIRValue *value = createValue(kind, type);
  if (value != nullptr) {
    value->setLiteralText(literalText);
  }
  return value;
}

//===----------------------------------------------------------------------===//
// Function helpers
//===----------------------------------------------------------------------===//

void VIRBuilder::appendParam(VIRFunction &function,
                             basic::StringRef name,
                             VIRType *type) {
  if (type == nullptr) {
    return;
  }

  function.addParam(name, type);
}

VIRValue *VIRBuilder::createParamValue(const VIRFunctionParam &param) {
  if (!param.hasType()) {
    return nullptr;
  }

  return createValue(VIRValueKind::FunctionParam,
                     const_cast<VIRType *>(param.getType()),
                     param.getName());
}

VIRValue *VIRBuilder::createParamValue(basic::StringRef name,
                                       VIRType *type) {
  return createValue(VIRValueKind::FunctionParam, type, name);
}

//===----------------------------------------------------------------------===//
// Instruction creation
//===----------------------------------------------------------------------===//

VIRInst *VIRBuilder::createInst(VIRInstKind kind) {
  auto inst = std::make_unique<VIRInst>(kind);
  return insertInst(std::move(inst));
}

VIRInst *VIRBuilder::createInst(VIRInstKind kind,
                                VIRType *resultType) {
  auto inst = std::make_unique<VIRInst>(kind, resultType);
  return insertInst(std::move(inst));
}

VIRInst *VIRBuilder::createInst(VIRInstKind kind,
                                VIRType *resultType,
                                basic::StringRef resultName) {
  auto inst = std::make_unique<VIRInst>(kind, resultType);
  inst->setResultName(resultName);
  return insertInst(std::move(inst));
}

VIRInst *VIRBuilder::insertInst(std::unique_ptr<VIRInst> inst) {
  if (InsertBlock_ == nullptr || !inst) {
    return nullptr;
  }
  return appendInstToBlock(*InsertBlock_, std::move(inst));
}

bool VIRBuilder::insertIntoCurrentBlock(std::unique_ptr<VIRInst> inst) {
  return insertInst(std::move(inst)) != nullptr;
}

VIRInst *VIRBuilder::createUnaryInst(VIRInstKind kind,
                                     VIRType *resultType,
                                     VIRValue *operand,
                                     basic::StringRef resultName) {
  if (operand == nullptr) {
    return nullptr;
  }

  auto inst = std::make_unique<VIRInst>(kind, resultType);
  if (!resultName.empty()) {
    inst->setResultName(resultName);
  }
  inst->addOperand(operand);
  return insertInst(std::move(inst));
}

VIRInst *VIRBuilder::createBinaryInst(VIRInstKind kind,
                                      VIRType *resultType,
                                      VIRValue *lhs,
                                      VIRValue *rhs,
                                      basic::StringRef resultName) {
  if (lhs == nullptr || rhs == nullptr) {
    return nullptr;
  }

  auto inst = std::make_unique<VIRInst>(kind, resultType);
  if (!resultName.empty()) {
    inst->setResultName(resultName);
  }
  inst->addOperand(lhs);
  inst->addOperand(rhs);
  return insertInst(std::move(inst));
}

VIRInst *VIRBuilder::createCallInst(VIRType *resultType,
                                    VIRValue *callee,
                                    const std::vector<VIRValue *> &args,
                                    basic::StringRef resultName) {
  if (callee == nullptr) {
    return nullptr;
  }

  auto inst = std::make_unique<VIRInst>(VIRInstKind::Call, resultType);
  if (!resultName.empty()) {
    inst->setResultName(resultName);
  }

  inst->addOperand(callee);
  for (VIRValue *arg : args) {
    if (arg != nullptr) {
      inst->addOperand(arg);
    }
  }

  return insertInst(std::move(inst));
}

VIRInst *VIRBuilder::createRetInst(VIRValue *value) {
  auto inst = std::make_unique<VIRInst>(VIRInstKind::Ret, nullptr);
  if (value != nullptr) {
    inst->addOperand(value);
  }
  return insertInst(std::move(inst));
}

VIRInst *VIRBuilder::createBrInst(VIRBasicBlock *target) {
  if (target == nullptr) {
    return nullptr;
  }

  auto inst = std::make_unique<VIRInst>(VIRInstKind::Br, nullptr);
  inst->setTrueTarget(reinterpret_cast<VIRBlock *>(target));
  return insertInst(std::move(inst));
}

VIRInst *VIRBuilder::createCondBrInst(VIRValue *condition,
                                      VIRBasicBlock *trueTarget,
                                      VIRBasicBlock *falseTarget) {
  if (condition == nullptr || trueTarget == nullptr || falseTarget == nullptr) {
    return nullptr;
  }

  auto inst = std::make_unique<VIRInst>(VIRInstKind::CondBr, nullptr);
  inst->addOperand(condition);
  inst->setTrueTarget(reinterpret_cast<VIRBlock *>(trueTarget));
  inst->setFalseTarget(reinterpret_cast<VIRBlock *>(falseTarget));
  return insertInst(std::move(inst));
}

VIRInst *VIRBuilder::createAllocaInst(VIRType *resultType,
                                      basic::StringRef resultName) {
  auto inst = std::make_unique<VIRInst>(VIRInstKind::Alloca, resultType);
  if (!resultName.empty()) {
    inst->setResultName(resultName);
  }
  return insertInst(std::move(inst));
}

VIRInst *VIRBuilder::createLoadInst(VIRType *resultType,
                                    VIRValue *address,
                                    basic::StringRef resultName) {
  if (address == nullptr) {
    return nullptr;
  }

  auto inst = std::make_unique<VIRInst>(VIRInstKind::Load, resultType);
  if (!resultName.empty()) {
    inst->setResultName(resultName);
  }
  inst->addOperand(address);
  return insertInst(std::move(inst));
}

VIRInst *VIRBuilder::createStoreInst(VIRValue *address,
                                     VIRValue *value) {
  if (address == nullptr || value == nullptr) {
    return nullptr;
  }

  auto inst = std::make_unique<VIRInst>(VIRInstKind::Store, nullptr);
  inst->addOperand(address);
  inst->addOperand(value);
  return insertInst(std::move(inst));
}

VIRInst *VIRBuilder::createCastInst(VIRInstKind kind,
                                    VIRType *resultType,
                                    VIRValue *value,
                                    basic::StringRef resultName) {
  if (value == nullptr) {
    return nullptr;
  }

  auto inst = std::make_unique<VIRInst>(kind, resultType);
  if (!resultName.empty()) {
    inst->setResultName(resultName);
  }
  inst->addOperand(value);
  return insertInst(std::move(inst));
}

//===----------------------------------------------------------------------===//
// Constants / literals
//===----------------------------------------------------------------------===//

VIRValue *VIRBuilder::getConstInt(VIRType *type,
                                  basic::StringRef literalText) {
  if (type == nullptr || !type->isIntegerType()) {
    return nullptr;
  }

  return createConstant(VIRValueKind::ConstInt, type, literalText);
}

VIRValue *VIRBuilder::getConstFloat(VIRType *type,
                                    basic::StringRef literalText) {
  if (type == nullptr || !type->isFloatingType()) {
    return nullptr;
  }

  return createConstant(VIRValueKind::ConstFloat, type, literalText);
}

VIRValue *VIRBuilder::getConstBool(bool value) {
  VIRValue *constValue = createValue(VIRValueKind::ConstBool, getBoolType());
  if (constValue != nullptr) {
    constValue->setLiteralText(value ? "true" : "false");
  }
  return constValue;
}

VIRValue *VIRBuilder::getConstString(basic::StringRef literalText) {
  return createConstant(VIRValueKind::ConstString, getStrType(), literalText);
}

VIRValue *VIRBuilder::getConstNull(VIRType *type) {
  return createConstant(VIRValueKind::ConstNull, type, "null");
}

VIRValue *VIRBuilder::getUndef(VIRType *type) {
  return createConstant(VIRValueKind::Undef, type, "undef");
}

//===----------------------------------------------------------------------===//
// Builtin/common type helpers
//===----------------------------------------------------------------------===//

VIRType *VIRBuilder::getVoidType() {
  return cacheBuiltinType(VIRTypeKind::Void);
}

VIRType *VIRBuilder::getBoolType() {
  return cacheBuiltinType(VIRTypeKind::Bool);
}

VIRType *VIRBuilder::getI8Type() {
  return cacheBuiltinType(VIRTypeKind::I8);
}

VIRType *VIRBuilder::getI16Type() {
  return cacheBuiltinType(VIRTypeKind::I16);
}

VIRType *VIRBuilder::getI32Type() {
  return cacheBuiltinType(VIRTypeKind::I32);
}

VIRType *VIRBuilder::getI64Type() {
  return cacheBuiltinType(VIRTypeKind::I64);
}

VIRType *VIRBuilder::getU8Type() {
  return cacheBuiltinType(VIRTypeKind::U8);
}

VIRType *VIRBuilder::getU16Type() {
  return cacheBuiltinType(VIRTypeKind::U16);
}

VIRType *VIRBuilder::getU32Type() {
  return cacheBuiltinType(VIRTypeKind::U32);
}

VIRType *VIRBuilder::getU64Type() {
  return cacheBuiltinType(VIRTypeKind::U64);
}

VIRType *VIRBuilder::getF32Type() {
  return cacheBuiltinType(VIRTypeKind::F32);
}

VIRType *VIRBuilder::getF64Type() {
  return cacheBuiltinType(VIRTypeKind::F64);
}

VIRType *VIRBuilder::getStrType() {
  return cacheBuiltinType(VIRTypeKind::Str);
}

//===----------------------------------------------------------------------===//
// State queries / maintenance
//===----------------------------------------------------------------------===//

void VIRBuilder::clearOwnedObjects() noexcept {
  OwnedTypes_.clear();
  OwnedValues_.clear();
}

//===----------------------------------------------------------------------===//
// Private helpers
//===----------------------------------------------------------------------===//

VIRType *VIRBuilder::cacheBuiltinType(VIRTypeKind kind) {
  for (const auto &owned : OwnedTypes_) {
    if (owned && owned->getKind() == kind && !owned->hasName()) {
      return owned.get();
    }
  }

  return createType(kind);
}

VIRInst *VIRBuilder::appendInstToBlock(VIRBasicBlock &block,
                                       std::unique_ptr<VIRInst> inst) {
  if (!inst) {
    return nullptr;
  }

  VIRInst *raw = inst.get();
  raw->setParentBlock(reinterpret_cast<VIRBlock *>(&block));

  if (raw->isTerminator()) {
    block.setHasTerminator(true);
  }

  block.addInstruction(std::move(inst));
  return raw;
}

} // namespace vir
} // namespace veyra