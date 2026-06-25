//===--- VIRValue.h - Veyra Intermediate Representation Values ------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public VIR value declarations for the Veyra compiler toolchain. This
// subsystem defines the stable VIR value model used after semantic analysis
// and before target lowering. It provides typed SSA-like values, constant
// carriers, parameter values, globals, and instruction-produced results in a
// deterministic, LLVM-friendly representation.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_VIR_VIRVALUE_H
#define VEYRA_VIR_VIRVALUE_H

#include "veyra/Basic/StringRef.h"

#include <cstdint>
#include <string>

namespace veyra {
namespace vir {

class VIRType;
class VIRInst;

//===----------------------------------------------------------------------===//
// VIR value kinds
//===----------------------------------------------------------------------===//

enum class VIRValueKind : std::uint16_t {
  Invalid = 0,

  // Constant-like values
  ConstInt,
  ConstFloat,
  ConstBool,
  ConstString,
  ConstNull,
  Undef,

  // Symbolic / storage-like values
  FunctionParam,
  Global,
  Local,
  Temporary,

  // Instruction-produced SSA value
  InstructionResult
};

[[nodiscard]] const char *toString(VIRValueKind kind) noexcept;

//===----------------------------------------------------------------------===//
// VIR value
//===----------------------------------------------------------------------===//

class VIRValue final {
public:
  VIRValue() = default;

  explicit VIRValue(VIRValueKind kind) noexcept
      : Kind_(kind) {}

  VIRValue(VIRValueKind kind,
           VIRType *type) noexcept
      : Kind_(kind),
        Type_(type) {}

  VIRValue(VIRValueKind kind,
           VIRType *type,
           basic::StringRef name)
      : Kind_(kind),
        Type_(type),
        Name_(name.str()) {}

  VIRValue(const VIRValue &) = default;
  VIRValue &operator=(const VIRValue &) = default;

  VIRValue(VIRValue &&) noexcept = default;
  VIRValue &operator=(VIRValue &&) noexcept = default;

  ~VIRValue() = default;

  //===--------------------------------------------------------------------===//
  // Identity / classification
  //===--------------------------------------------------------------------===//

  [[nodiscard]] VIRValueKind getKind() const noexcept {
    return Kind_;
  }

  void setKind(VIRValueKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Kind_ != VIRValueKind::Invalid && Type_ != nullptr;
  }

  [[nodiscard]] bool isConstant() const noexcept {
    switch (Kind_) {
    case VIRValueKind::ConstInt:
    case VIRValueKind::ConstFloat:
    case VIRValueKind::ConstBool:
    case VIRValueKind::ConstString:
    case VIRValueKind::ConstNull:
    case VIRValueKind::Undef:
      return true;
    default:
      return false;
    }
  }

  [[nodiscard]] bool isNamedValue() const noexcept {
    return !Name_.empty();
  }

  [[nodiscard]] bool isInstructionResult() const noexcept {
    return Kind_ == VIRValueKind::InstructionResult;
  }

  [[nodiscard]] bool isParameter() const noexcept {
    return Kind_ == VIRValueKind::FunctionParam;
  }

  [[nodiscard]] bool isGlobal() const noexcept {
    return Kind_ == VIRValueKind::Global;
  }

  [[nodiscard]] bool isTemporary() const noexcept {
    return Kind_ == VIRValueKind::Temporary;
  }

  //===--------------------------------------------------------------------===//
  // Type
  //===--------------------------------------------------------------------===//

  [[nodiscard]] VIRType *getType() noexcept {
    return Type_;
  }

  [[nodiscard]] const VIRType *getType() const noexcept {
    return Type_;
  }

  void setType(VIRType *type) noexcept {
    Type_ = type;
  }

  [[nodiscard]] bool hasType() const noexcept {
    return Type_ != nullptr;
  }

  //===--------------------------------------------------------------------===//
  // Naming
  //===--------------------------------------------------------------------===//

  [[nodiscard]] basic::StringRef getName() const noexcept {
    return basic::StringRef(Name_);
  }

  void setName(basic::StringRef name) {
    Name_ = name.str();
  }

  [[nodiscard]] bool hasName() const noexcept {
    return !Name_.empty();
  }

  //===--------------------------------------------------------------------===//
  // Constant payload text
  //===--------------------------------------------------------------------===//

  [[nodiscard]] basic::StringRef getLiteralText() const noexcept {
    return basic::StringRef(LiteralText_);
  }

  void setLiteralText(basic::StringRef text) {
    LiteralText_ = text.str();
  }

  [[nodiscard]] bool hasLiteralText() const noexcept {
    return !LiteralText_.empty();
  }

  //===--------------------------------------------------------------------===//
  // Defining instruction
  //===--------------------------------------------------------------------===//

  [[nodiscard]] VIRInst *getDefiningInst() noexcept {
    return DefiningInst_;
  }

  [[nodiscard]] const VIRInst *getDefiningInst() const noexcept {
    return DefiningInst_;
  }

  void setDefiningInst(VIRInst *inst) noexcept {
    DefiningInst_ = inst;
  }

  [[nodiscard]] bool hasDefiningInst() const noexcept {
    return DefiningInst_ != nullptr;
  }

  //===--------------------------------------------------------------------===//
  // Display helpers
  //===--------------------------------------------------------------------===//

  [[nodiscard]] std::string getDisplayName() const {
    if (!Name_.empty()) {
      return Name_;
    }
    if (!LiteralText_.empty()) {
      return LiteralText_;
    }
    return toString(Kind_);
  }

private:
  VIRValueKind Kind_ = VIRValueKind::Invalid;
  VIRType *Type_ = nullptr;
  std::string Name_;
  std::string LiteralText_;
  VIRInst *DefiningInst_ = nullptr;
};

} // namespace vir
} // namespace veyra

#endif // VEYRA_VIR_VIRVALUE_H