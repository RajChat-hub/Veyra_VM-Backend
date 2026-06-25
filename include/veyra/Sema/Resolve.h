//===--- Resolve.h - Veyra Semantic Resolution Helpers ---------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public semantic-resolution declarations for the Veyra compiler toolchain.
// This subsystem defines lightweight name, declaration, and type resolution
// helpers over the Veyra AST and semantic symbol table. It supports semantic
// analysis, type checking, member lookup, structural resolution, diagnostics,
// and later VIR lowering passes.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_SEMA_RESOLVE_H
#define VEYRA_SEMA_RESOLVE_H

#include "veyra/AST/Decl.h"
#include "veyra/AST/Expr.h"
#include "veyra/AST/Module.h"
#include "veyra/AST/Stmt.h"
#include "veyra/AST/Type.h"
#include "veyra/Basic/StringRef.h"
#include "veyra/Sema/NameLookup.h"
#include "veyra/Sema/SymbolTable.h"

namespace veyra {
namespace sema {

class Sema;

//===----------------------------------------------------------------------===//
// ResolveResult
//===----------------------------------------------------------------------===//

class ResolveResult final {
public:
  ResolveResult() = default;

  ResolveResult(const Symbol *symbol,
                const ast::Decl *decl = nullptr,
                const ast::TypeNode *type = nullptr) noexcept
      : Symbol_(symbol),
        Decl_(decl),
        Type_(type) {}

  [[nodiscard]] const Symbol *getSymbol() const noexcept {
    return Symbol_;
  }

  void setSymbol(const Symbol *symbol) noexcept {
    Symbol_ = symbol;
  }

  [[nodiscard]] const ast::Decl *getDecl() const noexcept {
    return Decl_;
  }

  void setDecl(const ast::Decl *decl) noexcept {
    Decl_ = decl;
  }

  [[nodiscard]] const ast::TypeNode *getType() const noexcept {
    return Type_;
  }

  void setType(const ast::TypeNode *type) noexcept {
    Type_ = type;
  }

  [[nodiscard]] bool hasSymbol() const noexcept {
    return Symbol_ != nullptr;
  }

  [[nodiscard]] bool hasDecl() const noexcept {
    return Decl_ != nullptr;
  }

  [[nodiscard]] bool hasType() const noexcept {
    return Type_ != nullptr;
  }

  [[nodiscard]] bool isValid() const noexcept;

  explicit operator bool() const noexcept {
    return isValid();
  }

  void clear() noexcept {
    Symbol_ = nullptr;
    Decl_ = nullptr;
    Type_ = nullptr;
  }

private:
  const Symbol *Symbol_ = nullptr;
  const ast::Decl *Decl_ = nullptr;
  const ast::TypeNode *Type_ = nullptr;
};

//===----------------------------------------------------------------------===//
// Resolve
//===----------------------------------------------------------------------===//

class Resolve final {
public:
  explicit Resolve(Sema &sema) noexcept;

  Resolve(const Resolve &) = delete;
  Resolve &operator=(const Resolve &) = delete;

  Resolve(Resolve &&) = delete;
  Resolve &operator=(Resolve &&) = delete;

  ~Resolve() = default;

  [[nodiscard]] Sema &getSema() noexcept;
  [[nodiscard]] const Sema &getSema() const noexcept;

  [[nodiscard]] SymbolTable &getSymbols() noexcept;
  [[nodiscard]] const SymbolTable &getSymbols() const noexcept;

  //===--------------------------------------------------------------------===//
  // Generic name resolution
  //===--------------------------------------------------------------------===//

  [[nodiscard]] ResolveResult resolveName(
      basic::StringRef name,
      LookupKind kind = LookupKind::Any) const noexcept;

  [[nodiscard]] ResolveResult resolveValueName(
      basic::StringRef name) const noexcept;

  [[nodiscard]] ResolveResult resolveTypeName(
      basic::StringRef name) const noexcept;

  [[nodiscard]] ResolveResult resolveFunctionName(
      basic::StringRef name) const noexcept;

  [[nodiscard]] const Symbol *resolveSymbol(
      basic::StringRef name,
      LookupKind kind = LookupKind::Any) const noexcept;

  [[nodiscard]] const ast::Decl *resolveDecl(
      basic::StringRef name,
      LookupKind kind = LookupKind::Any) const noexcept;

  [[nodiscard]] const ast::TypeNode *resolveTypeNode(
      basic::StringRef name) const noexcept;

  //===--------------------------------------------------------------------===//
  // Specific declaration resolution
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const ast::StructDecl *resolveStructDecl(
      basic::StringRef name) const noexcept;

  [[nodiscard]] const ast::EnumDecl *resolveEnumDecl(
      basic::StringRef name) const noexcept;

  [[nodiscard]] const ast::TypeAliasDecl *resolveTypeAliasDecl(
      basic::StringRef name) const noexcept;

  //===--------------------------------------------------------------------===//
  // Member / variant resolution
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const ast::FieldDecl *resolveStructField(
      const ast::StructDecl *structDecl,
      basic::StringRef fieldName) const noexcept;

  [[nodiscard]] LookupResult resolveEnumVariant(
      const ast::EnumDecl *enumDecl,
      basic::StringRef variantName) const noexcept;

  //===--------------------------------------------------------------------===//
  // Type desugaring / structural resolution
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const ast::TypeNode *desugarType(
      const ast::TypeNode *type) const noexcept;

  [[nodiscard]] bool isSameResolvedType(
      const ast::TypeNode *lhs,
      const ast::TypeNode *rhs) const noexcept;

  [[nodiscard]] bool isStructType(
      const ast::TypeNode *type) const noexcept;

  [[nodiscard]] bool isEnumType(
      const ast::TypeNode *type) const noexcept;

  [[nodiscard]] const ast::StructDecl *resolveStructFromType(
      const ast::TypeNode *type) const noexcept;

  [[nodiscard]] const ast::EnumDecl *resolveEnumFromType(
      const ast::TypeNode *type) const noexcept;

private:
  Sema &Sema_;
};

} // namespace sema
} // namespace veyra

#endif // VEYRA_SEMA_RESOLVE_H