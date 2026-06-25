//===--- VIRType.h - Veyra Intermediate Representation Types ---------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public VIR type declarations for the Veyra compiler toolchain. This
// subsystem defines the stable VIR type model used after semantic analysis
// and before target lowering. It provides deterministic, typed, LLVM-friendly
// type objects for scalars, pointers, arrays, functions, and structs.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_VIR_VIRTYPE_H
#define VEYRA_VIR_VIRTYPE_H

#include "veyra/Basic/StringRef.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vir {

//===----------------------------------------------------------------------===//
// VIR type kinds
//===----------------------------------------------------------------------===//

enum class VIRTypeKind : std::uint16_t {
  Invalid = 0,

  Void,
  Bool,

  I8,
  I16,
  I32,
  I64,

  U8,
  U16,
  U32,
  U64,

  F32,
  F64,

  Str,

  Pointer,
  Array,
  Function,
  Struct
};

[[nodiscard]] const char *toString(VIRTypeKind kind) noexcept;

//===----------------------------------------------------------------------===//
// VIR function signature helper
//===----------------------------------------------------------------------===//

class VIRFunctionSignature final {
public:
  VIRFunctionSignature() = default;

  [[nodiscard]] const std::vector<class VIRType *> &getParamTypes() const noexcept {
    return ParamTypes_;
  }

  [[nodiscard]] std::vector<class VIRType *> &getParamTypes() noexcept {
    return ParamTypes_;
  }

  void addParamType(class VIRType *type) {
    ParamTypes_.push_back(type);
  }

  [[nodiscard]] std::size_t getParamCount() const noexcept {
    return ParamTypes_.size();
  }

  [[nodiscard]] bool hasParams() const noexcept {
    return !ParamTypes_.empty();
  }

  [[nodiscard]] class VIRType *getParamType(std::size_t index) noexcept {
    if (index >= ParamTypes_.size()) {
      return nullptr;
    }
    return ParamTypes_[index];
  }

  [[nodiscard]] const class VIRType *getParamType(std::size_t index) const noexcept {
    if (index >= ParamTypes_.size()) {
      return nullptr;
    }
    return ParamTypes_[index];
  }

  [[nodiscard]] class VIRType *getReturnType() noexcept {
    return ReturnType_;
  }

  [[nodiscard]] const class VIRType *getReturnType() const noexcept {
    return ReturnType_;
  }

  void setReturnType(class VIRType *type) noexcept {
    ReturnType_ = type;
  }

  [[nodiscard]] bool hasReturnType() const noexcept {
    return ReturnType_ != nullptr;
  }

  void clear() noexcept {
    ParamTypes_.clear();
    ReturnType_ = nullptr;
  }

private:
  std::vector<class VIRType *> ParamTypes_;
  class VIRType *ReturnType_ = nullptr;
};

//===----------------------------------------------------------------------===//
// VIR struct field helper
//===----------------------------------------------------------------------===//

class VIRStructField final {
public:
  VIRStructField() = default;

  VIRStructField(basic::StringRef name,
                 class VIRType *type) noexcept
      : Name_(name.str()),
        Type_(type) {}

  [[nodiscard]] basic::StringRef getName() const noexcept {
    return basic::StringRef(Name_);
  }

  void setName(basic::StringRef name) {
    Name_ = name.str();
  }

  [[nodiscard]] class VIRType *getType() noexcept {
    return Type_;
  }

  [[nodiscard]] const class VIRType *getType() const noexcept {
    return Type_;
  }

  void setType(class VIRType *type) noexcept {
    Type_ = type;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return !Name_.empty() && Type_ != nullptr;
  }

private:
  std::string Name_;
  class VIRType *Type_ = nullptr;
};

//===----------------------------------------------------------------------===//
// VIR type
//===----------------------------------------------------------------------===//

class VIRType final {
public:
  VIRType() = default;

  explicit VIRType(VIRTypeKind kind) noexcept
      : Kind_(kind) {}

  VIRType(VIRTypeKind kind, basic::StringRef name)
      : Kind_(kind),
        Name_(name.str()) {}

  VIRType(const VIRType &) = default;
  VIRType &operator=(const VIRType &) = default;

  VIRType(VIRType &&) noexcept = default;
  VIRType &operator=(VIRType &&) noexcept = default;

  ~VIRType() = default;

  //===--------------------------------------------------------------------===//
  // Identity
  //===--------------------------------------------------------------------===//

  [[nodiscard]] VIRTypeKind getKind() const noexcept {
    return Kind_;
  }

  void setKind(VIRTypeKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] basic::StringRef getName() const noexcept {
    return basic::StringRef(Name_);
  }

  void setName(basic::StringRef name) {
    Name_ = name.str();
  }

  [[nodiscard]] bool hasName() const noexcept {
    return !Name_.empty();
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Kind_ != VIRTypeKind::Invalid;
  }

  //===--------------------------------------------------------------------===//
  // Classification helpers
  //===--------------------------------------------------------------------===//

  [[nodiscard]] bool isScalarType() const noexcept {
    switch (Kind_) {
    case VIRTypeKind::Bool:
    case VIRTypeKind::I8:
    case VIRTypeKind::I16:
    case VIRTypeKind::I32:
    case VIRTypeKind::I64:
    case VIRTypeKind::U8:
    case VIRTypeKind::U16:
    case VIRTypeKind::U32:
    case VIRTypeKind::U64:
    case VIRTypeKind::F32:
    case VIRTypeKind::F64:
      return true;
    default:
      return false;
    }
  }

  [[nodiscard]] bool isIntegerType() const noexcept {
    switch (Kind_) {
    case VIRTypeKind::I8:
    case VIRTypeKind::I16:
    case VIRTypeKind::I32:
    case VIRTypeKind::I64:
    case VIRTypeKind::U8:
    case VIRTypeKind::U16:
    case VIRTypeKind::U32:
    case VIRTypeKind::U64:
      return true;
    default:
      return false;
    }
  }

  [[nodiscard]] bool isSignedIntegerType() const noexcept {
    switch (Kind_) {
    case VIRTypeKind::I8:
    case VIRTypeKind::I16:
    case VIRTypeKind::I32:
    case VIRTypeKind::I64:
      return true;
    default:
      return false;
    }
  }

  [[nodiscard]] bool isUnsignedIntegerType() const noexcept {
    switch (Kind_) {
    case VIRTypeKind::U8:
    case VIRTypeKind::U16:
    case VIRTypeKind::U32:
    case VIRTypeKind::U64:
      return true;
    default:
      return false;
    }
  }

  [[nodiscard]] bool isFloatingType() const noexcept {
    return Kind_ == VIRTypeKind::F32 || Kind_ == VIRTypeKind::F64;
  }

  [[nodiscard]] bool isBooleanType() const noexcept {
    return Kind_ == VIRTypeKind::Bool;
  }

  [[nodiscard]] bool isVoidType() const noexcept {
    return Kind_ == VIRTypeKind::Void;
  }

  [[nodiscard]] bool isStringType() const noexcept {
    return Kind_ == VIRTypeKind::Str;
  }

  [[nodiscard]] bool isPointerType() const noexcept {
    return Kind_ == VIRTypeKind::Pointer;
  }

  [[nodiscard]] bool isArrayType() const noexcept {
    return Kind_ == VIRTypeKind::Array;
  }

  [[nodiscard]] bool isFunctionType() const noexcept {
    return Kind_ == VIRTypeKind::Function;
  }

  [[nodiscard]] bool isStructType() const noexcept {
    return Kind_ == VIRTypeKind::Struct;
  }

  //===--------------------------------------------------------------------===//
  // Pointer type payload
  //===--------------------------------------------------------------------===//

  [[nodiscard]] VIRType *getPointeeType() noexcept {
    return PointeeType_;
  }

  [[nodiscard]] const VIRType *getPointeeType() const noexcept {
    return PointeeType_;
  }

  void setPointeeType(VIRType *type) noexcept {
    PointeeType_ = type;
  }

  //===--------------------------------------------------------------------===//
  // Array type payload
  //===--------------------------------------------------------------------===//

  [[nodiscard]] VIRType *getElementType() noexcept {
    return ElementType_;
  }

  [[nodiscard]] const VIRType *getElementType() const noexcept {
    return ElementType_;
  }

  void setElementType(VIRType *type) noexcept {
    ElementType_ = type;
  }

  [[nodiscard]] std::uint64_t getElementCount() const noexcept {
    return ElementCount_;
  }

  void setElementCount(std::uint64_t count) noexcept {
    ElementCount_ = count;
  }

  //===--------------------------------------------------------------------===//
  // Function type payload
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const VIRFunctionSignature &getFunctionSignature() const noexcept {
    return FunctionSignature_;
  }

  [[nodiscard]] VIRFunctionSignature &getFunctionSignature() noexcept {
    return FunctionSignature_;
  }

  void setFunctionSignature(const VIRFunctionSignature &signature) {
    FunctionSignature_ = signature;
  }

  //===--------------------------------------------------------------------===//
  // Struct type payload
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const std::vector<VIRStructField> &getStructFields() const noexcept {
    return StructFields_;
  }

  [[nodiscard]] std::vector<VIRStructField> &getStructFields() noexcept {
    return StructFields_;
  }

  void addStructField(const VIRStructField &field) {
    StructFields_.push_back(field);
  }

  void addStructField(VIRStructField &&field) {
    StructFields_.push_back(std::move(field));
  }

  void addStructField(basic::StringRef name, VIRType *type) {
    StructFields_.emplace_back(name, type);
  }

  [[nodiscard]] std::size_t getStructFieldCount() const noexcept {
    return StructFields_.size();
  }

  [[nodiscard]] bool hasStructFields() const noexcept {
    return !StructFields_.empty();
  }

  [[nodiscard]] VIRStructField *getStructField(std::size_t index) noexcept {
    if (index >= StructFields_.size()) {
      return nullptr;
    }
    return &StructFields_[index];
  }

  [[nodiscard]] const VIRStructField *getStructField(std::size_t index) const noexcept {
    if (index >= StructFields_.size()) {
      return nullptr;
    }
    return &StructFields_[index];
  }

  [[nodiscard]] VIRStructField *findStructField(basic::StringRef name) noexcept {
    for (auto &field : StructFields_) {
      if (field.getName() == name) {
        return &field;
      }
    }
    return nullptr;
  }

  [[nodiscard]] const VIRStructField *findStructField(basic::StringRef name) const noexcept {
    for (const auto &field : StructFields_) {
      if (field.getName() == name) {
        return &field;
      }
    }
    return nullptr;
  }

  void clearStructFields() noexcept {
    StructFields_.clear();
  }

  //===--------------------------------------------------------------------===//
  // Display
  //===--------------------------------------------------------------------===//

  [[nodiscard]] std::string getDisplayName() const {
    if (!Name_.empty()) {
      return Name_;
    }
    return toString(Kind_);
  }

private:
  VIRTypeKind Kind_ = VIRTypeKind::Invalid;
  std::string Name_;

  VIRType *PointeeType_ = nullptr;

  VIRType *ElementType_ = nullptr;
  std::uint64_t ElementCount_ = 0;

  VIRFunctionSignature FunctionSignature_;
  std::vector<VIRStructField> StructFields_;
};

} // namespace vir
} // namespace veyra

#endif // VEYRA_VIR_VIRTYPE_H