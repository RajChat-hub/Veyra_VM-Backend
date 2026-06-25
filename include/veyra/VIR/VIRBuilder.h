//===--- VIRBuilder.h - Veyra Intermediate Representation Builder ----------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public VIR builder declarations for the Veyra compiler toolchain. This
// subsystem defines the stable VIR construction helper used after semantic
// analysis and during lowering. It provides deterministic, typed,
// LLVM-friendly routines for creating VIR modules, functions, blocks,
// instructions, values, and common control-flow patterns.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_VIR_VIRBUILDER_H
#define VEYRA_VIR_VIRBUILDER_H

#include "veyra/Basic/StringRef.h"
#include "veyra/VIR/VIRBlock.h"
#include "veyra/VIR/VIRFunction.h"
#include "veyra/VIR/VIRInst.h"
#include "veyra/VIR/VIRModule.h"
#include "veyra/VIR/VIRType.h"
#include "veyra/VIR/VIRValue.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace veyra {
namespace vir {

class VIRBuilder final {
public:
  VIRBuilder() = default;

  explicit VIRBuilder(VIRModule *module) noexcept
      : Module_(module) {}

  VIRBuilder(const VIRBuilder &) = delete;
  VIRBuilder &operator=(const VIRBuilder &) = delete;

  VIRBuilder(VIRBuilder &&) = delete;
  VIRBuilder &operator=(VIRBuilder &&) = delete;

  ~VIRBuilder() = default;

  //===--------------------------------------------------------------------===//
  // Core insertion state
  //===--------------------------------------------------------------------===//

  [[nodiscard]] VIRModule *getModule() noexcept {
    return Module_;
  }

  [[nodiscard]] const VIRModule *getModule() const noexcept {
    return Module_;
  }

  void setModule(VIRModule *module) noexcept {
    Module_ = module;
  }

  [[nodiscard]] VIRFunction *getCurrentFunction() noexcept {
    return CurrentFunction_;
  }

  [[nodiscard]] const VIRFunction *getCurrentFunction() const noexcept {
    return CurrentFunction_;
  }

  void setCurrentFunction(VIRFunction *function) noexcept {
    CurrentFunction_ = function;
  }

  [[nodiscard]] VIRBasicBlock *getInsertBlock() noexcept {
    return InsertBlock_;
  }

  [[nodiscard]] const VIRBasicBlock *getInsertBlock() const noexcept {
    return InsertBlock_;
  }

  void setInsertBlock(VIRBasicBlock *block) noexcept {
    InsertBlock_ = block;
  }

  void clearInsertPoint() noexcept {
    InsertBlock_ = nullptr;
  }

  [[nodiscard]] bool hasModule() const noexcept {
    return Module_ != nullptr;
  }

  [[nodiscard]] bool hasCurrentFunction() const noexcept {
    return CurrentFunction_ != nullptr;
  }

  [[nodiscard]] bool hasInsertBlock() const noexcept {
    return InsertBlock_ != nullptr;
  }

  //===--------------------------------------------------------------------===//
  // Module-level creation
  //===--------------------------------------------------------------------===//

  [[nodiscard]] VIRFunction *createFunction(basic::StringRef name,
                                            VIRType *returnType,
                                            VIRLinkageKind linkage =
                                                VIRLinkageKind::Internal,
                                            bool isDeclaration = false);

  [[nodiscard]] VIRBasicBlock *createBlock(basic::StringRef name);
  [[nodiscard]] VIRBasicBlock *createBlock(VIRFunction *function,
                                           basic::StringRef name);

  [[nodiscard]] VIRType *createType(VIRTypeKind kind);
  [[nodiscard]] VIRType *createNamedType(VIRTypeKind kind,
                                         basic::StringRef name);
  [[nodiscard]] VIRType *createPointerType(VIRType *pointeeType);
  [[nodiscard]] VIRType *createArrayType(VIRType *elementType,
                                         std::uint64_t elementCount);
  [[nodiscard]] VIRType *createFunctionType(const VIRFunctionSignature &signature);
  [[nodiscard]] VIRType *createStructType(basic::StringRef name);

  [[nodiscard]] VIRValue *createValue(VIRValueKind kind,
                                      VIRType *type);
  [[nodiscard]] VIRValue *createValue(VIRValueKind kind,
                                      VIRType *type,
                                      basic::StringRef name);
  [[nodiscard]] VIRValue *createConstant(VIRValueKind kind,
                                         VIRType *type,
                                         basic::StringRef literalText);

  //===--------------------------------------------------------------------===//
  // Function helpers
  //===--------------------------------------------------------------------===//

  void appendParam(VIRFunction &function,
                   basic::StringRef name,
                   VIRType *type);

  [[nodiscard]] VIRValue *createParamValue(const VIRFunctionParam &param);
  [[nodiscard]] VIRValue *createParamValue(basic::StringRef name,
                                           VIRType *type);

  //===--------------------------------------------------------------------===//
  // Instruction creation
  //===--------------------------------------------------------------------===//

  [[nodiscard]] VIRInst *createInst(VIRInstKind kind);
  [[nodiscard]] VIRInst *createInst(VIRInstKind kind,
                                    VIRType *resultType);
  [[nodiscard]] VIRInst *createInst(VIRInstKind kind,
                                    VIRType *resultType,
                                    basic::StringRef resultName);

  [[nodiscard]] VIRInst *insertInst(std::unique_ptr<VIRInst> inst);
  [[nodiscard]] bool insertIntoCurrentBlock(std::unique_ptr<VIRInst> inst);

  [[nodiscard]] VIRInst *createUnaryInst(VIRInstKind kind,
                                         VIRType *resultType,
                                         VIRValue *operand,
                                         basic::StringRef resultName = {});

  [[nodiscard]] VIRInst *createBinaryInst(VIRInstKind kind,
                                          VIRType *resultType,
                                          VIRValue *lhs,
                                          VIRValue *rhs,
                                          basic::StringRef resultName = {});

  [[nodiscard]] VIRInst *createCallInst(VIRType *resultType,
                                        VIRValue *callee,
                                        const std::vector<VIRValue *> &args,
                                        basic::StringRef resultName = {});

  [[nodiscard]] VIRInst *createRetInst(VIRValue *value = nullptr);
  [[nodiscard]] VIRInst *createBrInst(VIRBasicBlock *target);
  [[nodiscard]] VIRInst *createCondBrInst(VIRValue *condition,
                                          VIRBasicBlock *trueTarget,
                                          VIRBasicBlock *falseTarget);

  [[nodiscard]] VIRInst *createAllocaInst(VIRType *resultType,
                                          basic::StringRef resultName = {});

  [[nodiscard]] VIRInst *createLoadInst(VIRType *resultType,
                                        VIRValue *address,
                                        basic::StringRef resultName = {});

  [[nodiscard]] VIRInst *createStoreInst(VIRValue *address,
                                         VIRValue *value);

  [[nodiscard]] VIRInst *createCastInst(VIRInstKind kind,
                                        VIRType *resultType,
                                        VIRValue *value,
                                        basic::StringRef resultName = {});

  //===--------------------------------------------------------------------===//
  // Constants / literals
  //===--------------------------------------------------------------------===//

  [[nodiscard]] VIRValue *getConstInt(VIRType *type,
                                      basic::StringRef literalText);
  [[nodiscard]] VIRValue *getConstFloat(VIRType *type,
                                        basic::StringRef literalText);
  [[nodiscard]] VIRValue *getConstBool(bool value);
  [[nodiscard]] VIRValue *getConstString(basic::StringRef literalText);
  [[nodiscard]] VIRValue *getConstNull(VIRType *type);
  [[nodiscard]] VIRValue *getUndef(VIRType *type);

  //===--------------------------------------------------------------------===//
  // Builtin/common type helpers
  //===--------------------------------------------------------------------===//

  [[nodiscard]] VIRType *getVoidType();
  [[nodiscard]] VIRType *getBoolType();
  [[nodiscard]] VIRType *getI8Type();
  [[nodiscard]] VIRType *getI16Type();
  [[nodiscard]] VIRType *getI32Type();
  [[nodiscard]] VIRType *getI64Type();
  [[nodiscard]] VIRType *getU8Type();
  [[nodiscard]] VIRType *getU16Type();
  [[nodiscard]] VIRType *getU32Type();
  [[nodiscard]] VIRType *getU64Type();
  [[nodiscard]] VIRType *getF32Type();
  [[nodiscard]] VIRType *getF64Type();
  [[nodiscard]] VIRType *getStrType();

  //===--------------------------------------------------------------------===//
  // State queries / maintenance
  //===--------------------------------------------------------------------===//

  void clearOwnedObjects() noexcept;

  [[nodiscard]] std::size_t getOwnedTypeCount() const noexcept {
    return OwnedTypes_.size();
  }

  [[nodiscard]] std::size_t getOwnedValueCount() const noexcept {
    return OwnedValues_.size();
  }

private:
  [[nodiscard]] VIRType *cacheBuiltinType(VIRTypeKind kind);
  [[nodiscard]] VIRInst *appendInstToBlock(VIRBasicBlock &block,
                                           std::unique_ptr<VIRInst> inst);

private:
  VIRModule *Module_ = nullptr;
  VIRFunction *CurrentFunction_ = nullptr;
  VIRBasicBlock *InsertBlock_ = nullptr;
  std::vector<std::unique_ptr<VIRType>> OwnedTypes_;
  std::vector<std::unique_ptr<VIRValue>> OwnedValues_;
};

} // namespace vir
} // namespace veyra

#endif // VEYRA_VIR_VIRBUILDER_H