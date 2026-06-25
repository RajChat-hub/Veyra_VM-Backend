//===--- VIRInst.h - Veyra Intermediate Representation Instructions --------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public VIR instruction declarations for the Veyra compiler toolchain. This
// subsystem defines the stable VIR instruction model used after semantic
// analysis and before target lowering. It provides typed instruction kinds,
// operand storage, result naming, and structural helpers for deterministic,
// LLVM-friendly IR construction.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_VIR_VIRINST_H
#define VEYRA_VIR_VIRINST_H

#include "veyra/Basic/StringRef.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vir {

class VIRType;
class VIRValue;
class VIRBasicBlock;
using VIRBlock = VIRBasicBlock;

//===----------------------------------------------------------------------===//
// Instruction kinds
//===----------------------------------------------------------------------===//

enum class VIRInstKind : std::uint16_t {
  Invalid = 0,

  // Constants / aggregate formation
  ConstInt,
  ConstFloat,
  ConstBool,
  ConstString,
  ConstNull,
  Undef,
  AggregateInit,

  // Memory / object access
  Alloca,
  Load,
  Store,
  AddrOf,
  GetElementPtr,
  ExtractValue,
  InsertValue,

  // Arithmetic
  Add,
  Sub,
  Mul,
  Div,
  Mod,
  Neg,

  // Comparison
  ICmpEQ,
  ICmpNE,
  ICmpLT,
  ICmpLE,
  ICmpGT,
  ICmpGE,

  FCmpEQ,
  FCmpNE,
  FCmpLT,
  FCmpLE,
  FCmpGT,
  FCmpGE,

  // Logical / bitwise
  And,
  Or,
  Xor,
  Not,
  Shl,
  Shr,

  // Cast / conversion
  BitCast,
  IntCast,
  FloatCast,
  PtrCast,
  IntToFloat,
  FloatToInt,
  PtrToInt,
  IntToPtr,

  // Calls
  Call,

  // Control flow
  Br,
  CondBr,
  Ret,
  Unreachable,

  // Phi / SSA
  Phi,

  // Misc
  Copy,
  Select
};

[[nodiscard]] const char *toString(VIRInstKind kind) noexcept;

//===----------------------------------------------------------------------===//
// Instruction operand
//===----------------------------------------------------------------------===//

class VIRInstOperand final {
public:
  VIRInstOperand() = default;

  explicit VIRInstOperand(VIRValue *value) noexcept
      : Value_(value) {}

  [[nodiscard]] VIRValue *getValue() noexcept {
    return Value_;
  }

  [[nodiscard]] const VIRValue *getValue() const noexcept {
    return Value_;
  }

  void setValue(VIRValue *value) noexcept {
    Value_ = value;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Value_ != nullptr;
  }

private:
  VIRValue *Value_ = nullptr;
};

//===----------------------------------------------------------------------===//
// VIR instruction
//===----------------------------------------------------------------------===//

class VIRInst final {
public:
  VIRInst() = default;

  explicit VIRInst(VIRInstKind kind) noexcept
      : Kind_(kind) {}

  VIRInst(VIRInstKind kind, VIRType *resultType) noexcept
      : Kind_(kind),
        ResultType_(resultType) {}

  VIRInst(const VIRInst &) = delete;
  VIRInst &operator=(const VIRInst &) = delete;

  VIRInst(VIRInst &&) noexcept = default;
  VIRInst &operator=(VIRInst &&) noexcept = default;

  ~VIRInst() = default;

  //===--------------------------------------------------------------------===//
  // Identity / classification
  //===--------------------------------------------------------------------===//

  [[nodiscard]] VIRInstKind getKind() const noexcept {
    return Kind_;
  }

  void setKind(VIRInstKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Kind_ != VIRInstKind::Invalid;
  }

  [[nodiscard]] bool isTerminator() const noexcept {
    switch (Kind_) {
    case VIRInstKind::Br:
    case VIRInstKind::CondBr:
    case VIRInstKind::Ret:
    case VIRInstKind::Unreachable:
      return true;
    default:
      return false;
    }
  }

  [[nodiscard]] bool hasResult() const noexcept {
    return ResultType_ != nullptr;
  }

  [[nodiscard]] bool isMemoryInst() const noexcept {
    switch (Kind_) {
    case VIRInstKind::Alloca:
    case VIRInstKind::Load:
    case VIRInstKind::Store:
    case VIRInstKind::AddrOf:
    case VIRInstKind::GetElementPtr:
    case VIRInstKind::ExtractValue:
    case VIRInstKind::InsertValue:
      return true;
    default:
      return false;
    }
  }

  [[nodiscard]] bool isArithmeticInst() const noexcept {
    switch (Kind_) {
    case VIRInstKind::Add:
    case VIRInstKind::Sub:
    case VIRInstKind::Mul:
    case VIRInstKind::Div:
    case VIRInstKind::Mod:
    case VIRInstKind::Neg:
      return true;
    default:
      return false;
    }
  }

  [[nodiscard]] bool isCompareInst() const noexcept {
    switch (Kind_) {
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
      return true;
    default:
      return false;
    }
  }

  [[nodiscard]] bool isCastInst() const noexcept {
    switch (Kind_) {
    case VIRInstKind::BitCast:
    case VIRInstKind::IntCast:
    case VIRInstKind::FloatCast:
    case VIRInstKind::PtrCast:
    case VIRInstKind::IntToFloat:
    case VIRInstKind::FloatToInt:
    case VIRInstKind::PtrToInt:
    case VIRInstKind::IntToPtr:
      return true;
    default:
      return false;
    }
  }

  //===--------------------------------------------------------------------===//
  // Result
  //===--------------------------------------------------------------------===//

  [[nodiscard]] VIRType *getResultType() noexcept {
    return ResultType_;
  }

  [[nodiscard]] const VIRType *getResultType() const noexcept {
    return ResultType_;
  }

  void setResultType(VIRType *resultType) noexcept {
    ResultType_ = resultType;
  }

  [[nodiscard]] basic::StringRef getResultName() const noexcept {
    return basic::StringRef(ResultName_);
  }

  void setResultName(basic::StringRef resultName) {
    ResultName_ = resultName.str();
  }

  [[nodiscard]] bool hasResultName() const noexcept {
    return !ResultName_.empty();
  }

  //===--------------------------------------------------------------------===//
  // Parent block
  //===--------------------------------------------------------------------===//

  [[nodiscard]] VIRBlock *getParentBlock() noexcept {
    return ParentBlock_;
  }

  [[nodiscard]] const VIRBlock *getParentBlock() const noexcept {
    return ParentBlock_;
  }

  void setParentBlock(VIRBlock *parentBlock) noexcept {
    ParentBlock_ = parentBlock;
  }

  //===--------------------------------------------------------------------===//
  // Operands
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const std::vector<VIRInstOperand> &getOperands() const noexcept {
    return Operands_;
  }

  [[nodiscard]] std::vector<VIRInstOperand> &getOperands() noexcept {
    return Operands_;
  }

  void addOperand(const VIRInstOperand &operand) {
    Operands_.push_back(operand);
  }

  void addOperand(VIRInstOperand &&operand) {
    Operands_.push_back(std::move(operand));
  }

  void addOperand(VIRValue *value) {
    Operands_.emplace_back(value);
  }

  [[nodiscard]] std::size_t getOperandCount() const noexcept {
    return Operands_.size();
  }

  [[nodiscard]] bool hasOperands() const noexcept {
    return !Operands_.empty();
  }

  [[nodiscard]] VIRInstOperand *getOperand(std::size_t index) noexcept {
    if (index >= Operands_.size()) {
      return nullptr;
    }
    return &Operands_[index];
  }

  [[nodiscard]] const VIRInstOperand *getOperand(std::size_t index) const noexcept {
    if (index >= Operands_.size()) {
      return nullptr;
    }
    return &Operands_[index];
  }

  void clearOperands() noexcept {
    Operands_.clear();
  }

  //===--------------------------------------------------------------------===//
  // Branch targets
  //===--------------------------------------------------------------------===//

  [[nodiscard]] VIRBlock *getTrueTarget() noexcept {
    return TrueTarget_;
  }

  [[nodiscard]] const VIRBlock *getTrueTarget() const noexcept {
    return TrueTarget_;
  }

  void setTrueTarget(VIRBlock *target) noexcept {
    TrueTarget_ = target;
  }

  [[nodiscard]] VIRBlock *getFalseTarget() noexcept {
    return FalseTarget_;
  }

  [[nodiscard]] const VIRBlock *getFalseTarget() const noexcept {
    return FalseTarget_;
  }

  void setFalseTarget(VIRBlock *target) noexcept {
    FalseTarget_ = target;
  }

  [[nodiscard]] bool hasTrueTarget() const noexcept {
    return TrueTarget_ != nullptr;
  }

  [[nodiscard]] bool hasFalseTarget() const noexcept {
    return FalseTarget_ != nullptr;
  }

  //===--------------------------------------------------------------------===//
  // Display helpers
  //===--------------------------------------------------------------------===//

  [[nodiscard]] std::string getDisplayName() const {
    if (!ResultName_.empty()) {
      return ResultName_;
    }
    return toString(Kind_);
  }

private:
  VIRInstKind Kind_ = VIRInstKind::Invalid;
  VIRType *ResultType_ = nullptr;
  std::string ResultName_;
  VIRBlock *ParentBlock_ = nullptr;
  std::vector<VIRInstOperand> Operands_;
  VIRBlock *TrueTarget_ = nullptr;
  VIRBlock *FalseTarget_ = nullptr;
};

} // namespace vir
} // namespace veyra

#endif // VEYRA_VIR_VIRINST_H