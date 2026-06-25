//===--- Type.h - Veyra Type AST Nodes ------------------------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public type AST node declarations for the Veyra compiler toolchain. This
// subsystem defines the stable type-node hierarchy used by parsing, semantic
// analysis, diagnostics, type checking, and later VIR lowering.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_AST_TYPE_H
#define VEYRA_AST_TYPE_H

#include "veyra/AST/ASTNode.h"
#include "veyra/Basic/StringRef.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace veyra {
namespace ast {

//===----------------------------------------------------------------------===//
// Type helpers
//===----------------------------------------------------------------------===//

enum class BuiltinTypeKind : std::uint8_t {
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

  Str
};

[[nodiscard]] const char *toString(BuiltinTypeKind kind) noexcept;
[[nodiscard]] BuiltinTypeKind builtinTypeFromKeyword(basic::StringRef text) noexcept;

//===----------------------------------------------------------------------===//
// Builtin type
//===----------------------------------------------------------------------===//

class BuiltinTypeNode final : public TypeNode {
public:
  BuiltinTypeNode(basic::SourceRange range,
                  BuiltinTypeKind builtinKind) noexcept
      : TypeNode(ASTNodeKind::BuiltinType, range),
        BuiltinKind_(builtinKind) {}

  [[nodiscard]] BuiltinTypeKind getBuiltinKind() const noexcept {
    return BuiltinKind_;
  }

  void setBuiltinKind(BuiltinTypeKind kind) noexcept {
    BuiltinKind_ = kind;
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::BuiltinType;
  }

private:
  BuiltinTypeKind BuiltinKind_ = BuiltinTypeKind::Invalid;
};

//===----------------------------------------------------------------------===//
// Named type
//===----------------------------------------------------------------------===//

class NamedTypeNode final : public TypeNode {
public:
  NamedTypeNode(basic::SourceRange range,
                basic::StringRef name) noexcept
      : TypeNode(ASTNodeKind::NamedType, range),
        Name_(name.str()) {}

  [[nodiscard]] basic::StringRef getName() const noexcept {
    return basic::StringRef(Name_);
  }

  void setName(basic::StringRef name) {
    Name_ = name.str();
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::NamedType;
  }

private:
  std::string Name_;
};

//===----------------------------------------------------------------------===//
// Pointer type
//===----------------------------------------------------------------------===//

class PointerTypeNode final : public TypeNode {
public:
  PointerTypeNode(basic::SourceRange range,
                  std::unique_ptr<TypeNode> pointeeType) noexcept
      : TypeNode(ASTNodeKind::PointerType, range),
        PointeeType_(std::move(pointeeType)) {}

  [[nodiscard]] const TypeNode *getPointeeType() const noexcept {
    return PointeeType_.get();
  }

  [[nodiscard]] TypeNode *getPointeeType() noexcept {
    return PointeeType_.get();
  }

  void setPointeeType(std::unique_ptr<TypeNode> pointeeType) noexcept {
    PointeeType_ = std::move(pointeeType);
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::PointerType;
  }

private:
  std::unique_ptr<TypeNode> PointeeType_;
};

//===----------------------------------------------------------------------===//
// Array type
//===----------------------------------------------------------------------===//

class ArrayTypeNode final : public TypeNode {
public:
  ArrayTypeNode(basic::SourceRange range,
                std::uint64_t elementCount,
                std::unique_ptr<TypeNode> elementType) noexcept
      : TypeNode(ASTNodeKind::ArrayType, range),
        ElementCount_(elementCount),
        ElementType_(std::move(elementType)) {}

  [[nodiscard]] std::uint64_t getElementCount() const noexcept {
    return ElementCount_;
  }

  void setElementCount(std::uint64_t count) noexcept {
    ElementCount_ = count;
  }

  [[nodiscard]] const TypeNode *getElementType() const noexcept {
    return ElementType_.get();
  }

  [[nodiscard]] TypeNode *getElementType() noexcept {
    return ElementType_.get();
  }

  void setElementType(std::unique_ptr<TypeNode> elementType) noexcept {
    ElementType_ = std::move(elementType);
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::ArrayType;
  }

private:
  std::uint64_t ElementCount_ = 0;
  std::unique_ptr<TypeNode> ElementType_;
};

//===----------------------------------------------------------------------===//
// Function type
//===----------------------------------------------------------------------===//

class FunctionTypeNode final : public TypeNode {
public:
  explicit FunctionTypeNode(basic::SourceRange range) noexcept
      : TypeNode(ASTNodeKind::FunctionType, range) {}

  [[nodiscard]] const std::vector<std::unique_ptr<TypeNode>> &getParamTypes() const noexcept {
    return ParamTypes_;
  }

  [[nodiscard]] std::vector<std::unique_ptr<TypeNode>> &getParamTypes() noexcept {
    return ParamTypes_;
  }

  [[nodiscard]] std::size_t getParamTypeCount() const noexcept {
    return ParamTypes_.size();
  }

  [[nodiscard]] TypeNode *getParamType(std::size_t index) noexcept {
    return index < ParamTypes_.size() ? ParamTypes_[index].get() : nullptr;
  }

  [[nodiscard]] const TypeNode *getParamType(std::size_t index) const noexcept {
    return index < ParamTypes_.size() ? ParamTypes_[index].get() : nullptr;
  }

  void addParamType(std::unique_ptr<TypeNode> paramType) {
    ParamTypes_.push_back(std::move(paramType));
  }

  [[nodiscard]] const TypeNode *getReturnType() const noexcept {
    return ReturnType_.get();
  }

  [[nodiscard]] TypeNode *getReturnType() noexcept {
    return ReturnType_.get();
  }

  void setReturnType(std::unique_ptr<TypeNode> returnType) noexcept {
    ReturnType_ = std::move(returnType);
  }

  [[nodiscard]] bool hasReturnType() const noexcept {
    return static_cast<bool>(ReturnType_);
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::FunctionType;
  }

private:
  std::vector<std::unique_ptr<TypeNode>> ParamTypes_;
  std::unique_ptr<TypeNode> ReturnType_;
};

} // namespace ast
} // namespace veyra

#endif // VEYRA_AST_TYPE_H