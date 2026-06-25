//===--- Decl.h - Veyra Declaration AST Nodes -----------------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public declaration AST node declarations for the Veyra compiler toolchain.
// This subsystem defines the stable declaration hierarchy used by parsing,
// semantic analysis, diagnostics, constant evaluation, and later VIR lowering.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_AST_DECL_H
#define VEYRA_AST_DECL_H

#include "veyra/AST/ASTNode.h"
#include "veyra/Basic/StringRef.h"

#include <memory>
#include <string>
#include <vector>

namespace veyra {
namespace ast {

class Expr;
class Stmt;
class TypeNode;

//===----------------------------------------------------------------------===//
// Common declaration base
//===----------------------------------------------------------------------===//

class NamedDecl : public Decl {
public:
  NamedDecl(ASTNodeKind kind,
            basic::SourceRange range,
            basic::StringRef name) noexcept
      : Decl(kind, range), Name_(name.str()) {}

  [[nodiscard]] basic::StringRef getName() const noexcept {
    return basic::StringRef(Name_);
  }

  void setName(basic::StringRef name) {
    Name_ = name.str();
  }

private:
  std::string Name_;
};

//===----------------------------------------------------------------------===//
// Module / import declarations
//===----------------------------------------------------------------------===//

class ModuleDecl final : public Decl {
public:
  ModuleDecl(basic::SourceRange range,
             basic::StringRef qualifiedName) noexcept
      : Decl(ASTNodeKind::ModuleDecl, range),
        QualifiedName_(qualifiedName.str()) {}

  [[nodiscard]] basic::StringRef getQualifiedName() const noexcept {
    return basic::StringRef(QualifiedName_);
  }

  [[nodiscard]] basic::StringRef getModuleName() const noexcept {
    return getQualifiedName();
  }

  void setQualifiedName(basic::StringRef name) {
    QualifiedName_ = name.str();
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::ModuleDecl;
  }

private:
  std::string QualifiedName_;
};

class ImportDecl final : public Decl {
public:
  ImportDecl(basic::SourceRange range,
             basic::StringRef qualifiedName) noexcept
      : Decl(ASTNodeKind::ImportDecl, range),
        QualifiedName_(qualifiedName.str()) {}

  [[nodiscard]] basic::StringRef getQualifiedName() const noexcept {
    return basic::StringRef(QualifiedName_);
  }

  [[nodiscard]] basic::StringRef getModuleName() const noexcept {
    return getQualifiedName();
  }

  void setQualifiedName(basic::StringRef name) {
    QualifiedName_ = name.str();
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::ImportDecl;
  }

private:
  std::string QualifiedName_;
};

//===----------------------------------------------------------------------===//
// Type alias / const declarations
//===----------------------------------------------------------------------===//

class TypeAliasDecl final : public NamedDecl {
public:
  TypeAliasDecl(basic::SourceRange range,
                basic::StringRef name,
                std::unique_ptr<TypeNode> aliasedType) noexcept
      : NamedDecl(ASTNodeKind::TypeAliasDecl, range, name),
        AliasedType_(std::move(aliasedType)) {}

  [[nodiscard]] const TypeNode *getAliasedType() const noexcept {
    return AliasedType_.get();
  }

  [[nodiscard]] TypeNode *getAliasedType() noexcept {
    return AliasedType_.get();
  }

  void setAliasedType(std::unique_ptr<TypeNode> type) noexcept {
    AliasedType_ = std::move(type);
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::TypeAliasDecl;
  }

private:
  std::unique_ptr<TypeNode> AliasedType_;
};

class ConstDecl final : public NamedDecl {
public:
  ConstDecl(basic::SourceRange range,
            basic::StringRef name,
            std::unique_ptr<TypeNode> type,
            std::unique_ptr<Expr> initializer) noexcept
      : NamedDecl(ASTNodeKind::ConstDecl, range, name),
        Type_(std::move(type)),
        Initializer_(std::move(initializer)) {}

  [[nodiscard]] const TypeNode *getType() const noexcept {
    return Type_.get();
  }

  [[nodiscard]] TypeNode *getType() noexcept {
    return Type_.get();
  }

  void setType(std::unique_ptr<TypeNode> type) noexcept {
    Type_ = std::move(type);
  }

  [[nodiscard]] const Expr *getInitializer() const noexcept {
    return Initializer_.get();
  }

  [[nodiscard]] Expr *getInitializer() noexcept {
    return Initializer_.get();
  }

  void setInitializer(std::unique_ptr<Expr> initializer) noexcept {
    Initializer_ = std::move(initializer);
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::ConstDecl;
  }

private:
  std::unique_ptr<TypeNode> Type_;
  std::unique_ptr<Expr> Initializer_;
};

//===----------------------------------------------------------------------===//
// Field / parameter declarations
//===----------------------------------------------------------------------===//

class FieldDecl final : public NamedDecl {
public:
  FieldDecl(basic::SourceRange range,
            basic::StringRef name,
            std::unique_ptr<TypeNode> type) noexcept
      : NamedDecl(ASTNodeKind::FieldDecl, range, name),
        Type_(std::move(type)) {}

  [[nodiscard]] const TypeNode *getType() const noexcept {
    return Type_.get();
  }

  [[nodiscard]] TypeNode *getType() noexcept {
    return Type_.get();
  }

  void setType(std::unique_ptr<TypeNode> type) noexcept {
    Type_ = std::move(type);
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::FieldDecl;
  }

private:
  std::unique_ptr<TypeNode> Type_;
};

class ParamDecl final : public NamedDecl {
public:
  ParamDecl(basic::SourceRange range,
            basic::StringRef name,
            std::unique_ptr<TypeNode> type) noexcept
      : NamedDecl(ASTNodeKind::ParamDecl, range, name),
        Type_(std::move(type)) {}

  [[nodiscard]] const TypeNode *getType() const noexcept {
    return Type_.get();
  }

  [[nodiscard]] TypeNode *getType() noexcept {
    return Type_.get();
  }

  void setType(std::unique_ptr<TypeNode> type) noexcept {
    Type_ = std::move(type);
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::ParamDecl;
  }

private:
  std::unique_ptr<TypeNode> Type_;
};

//===----------------------------------------------------------------------===//
// Function declaration
//===----------------------------------------------------------------------===//

class FuncDecl final : public NamedDecl {
public:
  FuncDecl(basic::SourceRange range,
           basic::StringRef name) noexcept
      : NamedDecl(ASTNodeKind::FuncDecl, range, name) {}

  [[nodiscard]] const std::vector<std::unique_ptr<ParamDecl>> &getParams() const noexcept {
    return Params_;
  }

  [[nodiscard]] std::vector<std::unique_ptr<ParamDecl>> &getParams() noexcept {
    return Params_;
  }

  [[nodiscard]] std::size_t getParamCount() const noexcept {
    return Params_.size();
  }

  [[nodiscard]] ParamDecl *getParam(std::size_t index) noexcept {
    return index < Params_.size() ? Params_[index].get() : nullptr;
  }

  [[nodiscard]] const ParamDecl *getParam(std::size_t index) const noexcept {
    return index < Params_.size() ? Params_[index].get() : nullptr;
  }

  void addParam(std::unique_ptr<ParamDecl> param) {
    Params_.push_back(std::move(param));
  }

  [[nodiscard]] const TypeNode *getReturnType() const noexcept {
    return ReturnType_.get();
  }

  [[nodiscard]] TypeNode *getReturnType() noexcept {
    return ReturnType_.get();
  }

  void setReturnType(std::unique_ptr<TypeNode> type) noexcept {
    ReturnType_ = std::move(type);
  }

  [[nodiscard]] const Stmt *getBody() const noexcept {
    return Body_.get();
  }

  [[nodiscard]] Stmt *getBody() noexcept {
    return Body_.get();
  }

  void setBody(std::unique_ptr<Stmt> body) noexcept {
    Body_ = std::move(body);
  }

  [[nodiscard]] bool isExtern() const noexcept {
    return IsExtern_;
  }

  void setExtern(bool value) noexcept {
    IsExtern_ = value;
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::FuncDecl;
  }

private:
  std::vector<std::unique_ptr<ParamDecl>> Params_;
  std::unique_ptr<TypeNode> ReturnType_;
  std::unique_ptr<Stmt> Body_;
  bool IsExtern_ = false;
};

//===----------------------------------------------------------------------===//
// Struct declaration
//===----------------------------------------------------------------------===//

class StructDecl final : public NamedDecl {
public:
  StructDecl(basic::SourceRange range,
             basic::StringRef name) noexcept
      : NamedDecl(ASTNodeKind::StructDecl, range, name) {}

  [[nodiscard]] const std::vector<std::unique_ptr<FieldDecl>> &getFields() const noexcept {
    return Fields_;
  }

  [[nodiscard]] std::vector<std::unique_ptr<FieldDecl>> &getFields() noexcept {
    return Fields_;
  }

  [[nodiscard]] std::size_t getFieldCount() const noexcept {
    return Fields_.size();
  }

  [[nodiscard]] FieldDecl *getField(std::size_t index) noexcept {
    return index < Fields_.size() ? Fields_[index].get() : nullptr;
  }

  [[nodiscard]] const FieldDecl *getField(std::size_t index) const noexcept {
    return index < Fields_.size() ? Fields_[index].get() : nullptr;
  }

  void addField(std::unique_ptr<FieldDecl> field) {
    Fields_.push_back(std::move(field));
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::StructDecl;
  }

private:
  std::vector<std::unique_ptr<FieldDecl>> Fields_;
};

//===----------------------------------------------------------------------===//
// Enum declaration
//===----------------------------------------------------------------------===//

class EnumDecl final : public NamedDecl {
public:
  struct Variant final {
    std::string Name;
    std::vector<std::unique_ptr<TypeNode>> PayloadTypes;

    Variant() = default;

    explicit Variant(basic::StringRef name)
        : Name(name.str()) {}
  };

  EnumDecl(basic::SourceRange range,
           basic::StringRef name) noexcept
      : NamedDecl(ASTNodeKind::EnumDecl, range, name) {}

  [[nodiscard]] const std::vector<Variant> &getVariants() const noexcept {
    return Variants_;
  }

  [[nodiscard]] std::vector<Variant> &getVariants() noexcept {
    return Variants_;
  }

  void addVariant(Variant variant) {
    Variants_.push_back(std::move(variant));
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::EnumDecl;
  }

private:
  std::vector<Variant> Variants_;
};

} // namespace ast
} // namespace veyra

#endif // VEYRA_AST_DECL_H