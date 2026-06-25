//===--- Resolve.cpp - Veyra Semantic Resolution Helpers -------------------===//
//
// This file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Semantic resolution helper implementation for the Veyra compiler toolchain.
// This layer provides lightweight declaration/type/name resolution utilities
// over the AST and semantic symbol table. It is intentionally conservative and
// deterministic for Veyra v0.1.
//
// NOTE:
// This implementation assumes a corresponding Resolve.h with the APIs used
// below. The design matches the rest of the Veyra semantic subsystem already
// established in your tree.
//
//===----------------------------------------------------------------------===//

#include "veyra/Sema/Resolve.h"

#include "veyra/Sema/NameLookup.h"
#include "veyra/Sema/Sema.h"                  

namespace veyra {
namespace sema {
namespace {

const ast::StructDecl *resolveStructFromSymbol(const Symbol *symbol) noexcept {
  if (symbol == nullptr || symbol->getDecl() == nullptr) {
    return nullptr;
  }

  const ast::Decl *decl = symbol->getDecl();
  if (decl->getKind() != ast::ASTNodeKind::StructDecl) {
    return nullptr;
  }

  return static_cast<const ast::StructDecl *>(decl);
}

const ast::EnumDecl *resolveEnumFromSymbol(const Symbol *symbol) noexcept {
  if (symbol == nullptr || symbol->getDecl() == nullptr) {
    return nullptr;
  }

  const ast::Decl *decl = symbol->getDecl();
  if (decl->getKind() != ast::ASTNodeKind::EnumDecl) {
    return nullptr;
  }

  return static_cast<const ast::EnumDecl *>(decl);
}

const ast::TypeAliasDecl *resolveTypeAliasFromSymbol(const Symbol *symbol) noexcept {
  if (symbol == nullptr || symbol->getDecl() == nullptr) {
    return nullptr;
  }

  const ast::Decl *decl = symbol->getDecl();
  if (decl->getKind() != ast::ASTNodeKind::TypeAliasDecl) {
    return nullptr;
  }

  return static_cast<const ast::TypeAliasDecl *>(decl);
}

} // namespace

//===----------------------------------------------------------------------===//
// ResolveResult
//===----------------------------------------------------------------------===//

bool ResolveResult::isValid() const noexcept {
  return Decl_ != nullptr || Type_ != nullptr || Symbol_ != nullptr;
}

//===----------------------------------------------------------------------===//
// Resolve
//===----------------------------------------------------------------------===//

Resolve::Resolve(Sema &sema) noexcept
    : Sema_(sema) {}

Sema &Resolve::getSema() noexcept {
  return Sema_;
}

const Sema &Resolve::getSema() const noexcept {
  return Sema_;
}

SymbolTable &Resolve::getSymbols() noexcept {
  return Sema_.getSymbolTable();
}

const SymbolTable &Resolve::getSymbols() const noexcept {
  return Sema_.getSymbolTable();
}

ResolveResult Resolve::resolveName(basic::StringRef name,
                                   LookupKind kind) const noexcept {
  ResolveResult result;

  const Symbol *symbol = NameLookup::lookupOne(getSymbols(), name, kind);
  if (symbol == nullptr) {
    return result;
  }

  result.setSymbol(symbol);
  result.setDecl(symbol->getDecl());
  result.setType(symbol->getType());
  return result;
}

ResolveResult Resolve::resolveValueName(basic::StringRef name) const noexcept {
  return resolveName(name, LookupKind::Value);
}

ResolveResult Resolve::resolveTypeName(basic::StringRef name) const noexcept {
  return resolveName(name, LookupKind::Type);
}

ResolveResult Resolve::resolveFunctionName(basic::StringRef name) const noexcept {
  return resolveName(name, LookupKind::Function);
}

const Symbol *Resolve::resolveSymbol(basic::StringRef name,
                                     LookupKind kind) const noexcept {
  return NameLookup::lookupOne(getSymbols(), name, kind);
}

const ast::Decl *Resolve::resolveDecl(basic::StringRef name,
                                      LookupKind kind) const noexcept {
  const Symbol *symbol = resolveSymbol(name, kind);
  return symbol != nullptr ? symbol->getDecl() : nullptr;
}

const ast::TypeNode *Resolve::resolveTypeNode(basic::StringRef name) const noexcept {
  const Symbol *symbol = NameLookup::lookupType(getSymbols(), name);
  if (symbol == nullptr) {
    return nullptr;
  }

  if (symbol->getType() != nullptr) {
    return symbol->getType();
  }

  if (const auto *aliasDecl = resolveTypeAliasFromSymbol(symbol)) {
    return aliasDecl->getAliasedType();
  }

  return nullptr;
}

const ast::StructDecl *Resolve::resolveStructDecl(basic::StringRef name) const noexcept {
  const Symbol *symbol = NameLookup::lookupType(getSymbols(), name);
  return resolveStructFromSymbol(symbol);
}

const ast::EnumDecl *Resolve::resolveEnumDecl(basic::StringRef name) const noexcept {
  const Symbol *symbol = NameLookup::lookupType(getSymbols(), name);
  return resolveEnumFromSymbol(symbol);
}

const ast::TypeAliasDecl *Resolve::resolveTypeAliasDecl(basic::StringRef name) const noexcept {
  const Symbol *symbol = NameLookup::lookupType(getSymbols(), name);
  return resolveTypeAliasFromSymbol(symbol);
}

const ast::FieldDecl *Resolve::resolveStructField(const ast::StructDecl *structDecl,
                                                  basic::StringRef fieldName) const noexcept {
  return NameLookup::lookupField(structDecl, fieldName);
}

LookupResult Resolve::resolveEnumVariant(const ast::EnumDecl *enumDecl,
                                         basic::StringRef variantName) const noexcept {
  return NameLookup::lookupEnumVariant(enumDecl, variantName);
}

const ast::TypeNode *Resolve::desugarType(const ast::TypeNode *type) const noexcept {
  if (type == nullptr) {
    return nullptr;
  }

  switch (type->getKind()) {
  case ast::ASTNodeKind::BuiltinType:
    return type;

  case ast::ASTNodeKind::NamedType: {
    const auto *named = static_cast<const ast::NamedTypeNode *>(type);
    const ast::TypeNode *resolved = resolveTypeNode(named->getName());
    return resolved != nullptr ? desugarType(resolved) : type;
  }

  case ast::ASTNodeKind::PointerType: {
    const auto *ptr = static_cast<const ast::PointerTypeNode *>(type);
    const ast::TypeNode *pointee = ptr->getPointeeType();
    return pointee != nullptr ? type : nullptr;
  }

  case ast::ASTNodeKind::ArrayType: {
    const auto *arr = static_cast<const ast::ArrayTypeNode *>(type);
    const ast::TypeNode *element = arr->getElementType();
    return element != nullptr ? type : nullptr;
  }

  case ast::ASTNodeKind::FunctionType:
    return type;

  default:
    return type;
  }
}

bool Resolve::isSameResolvedType(const ast::TypeNode *lhs,
                                 const ast::TypeNode *rhs) const noexcept {
  lhs = desugarType(lhs);
  rhs = desugarType(rhs);

  if (lhs == rhs) {
    return true;
  }

  if (lhs == nullptr || rhs == nullptr) {
    return false;
  }

  if (lhs->getKind() != rhs->getKind()) {
    return false;
  }

  switch (lhs->getKind()) {
  case ast::ASTNodeKind::BuiltinType: {
    const auto *l = static_cast<const ast::BuiltinTypeNode *>(lhs);
    const auto *r = static_cast<const ast::BuiltinTypeNode *>(rhs);
    return l->getBuiltinKind() == r->getBuiltinKind();
  }

  case ast::ASTNodeKind::NamedType: {
    const auto *l = static_cast<const ast::NamedTypeNode *>(lhs);
    const auto *r = static_cast<const ast::NamedTypeNode *>(rhs);
    return l->getName() == r->getName();
  }

  case ast::ASTNodeKind::PointerType: {
    const auto *l = static_cast<const ast::PointerTypeNode *>(lhs);
    const auto *r = static_cast<const ast::PointerTypeNode *>(rhs);
    return isSameResolvedType(l->getPointeeType(), r->getPointeeType());
  }

  case ast::ASTNodeKind::ArrayType: {
    const auto *l = static_cast<const ast::ArrayTypeNode *>(lhs);
    const auto *r = static_cast<const ast::ArrayTypeNode *>(rhs);

    return l->getElementCount() == r->getElementCount() &&
           isSameResolvedType(l->getElementType(), r->getElementType());
  }

  case ast::ASTNodeKind::FunctionType: {
    const auto *l = static_cast<const ast::FunctionTypeNode *>(lhs);
    const auto *r = static_cast<const ast::FunctionTypeNode *>(rhs);

    if (l->getParamTypes().size() != r->getParamTypes().size()) {
      return false;
    }

    for (std::size_t i = 0; i < l->getParamTypes().size(); ++i) {
      const ast::TypeNode *lp = l->getParamTypes()[i].get();
      const ast::TypeNode *rp = r->getParamTypes()[i].get();
      if (!isSameResolvedType(lp, rp)) {
        return false;
      }
    }

    return isSameResolvedType(l->getReturnType(), r->getReturnType());
  }

  default:
    return false;
  }
}

bool Resolve::isStructType(const ast::TypeNode *type) const noexcept {
  type = desugarType(type);
  if (type == nullptr) {
    return false;
  }

  if (type->getKind() == ast::ASTNodeKind::NamedType) {
    const auto *named = static_cast<const ast::NamedTypeNode *>(type);
    return resolveStructDecl(named->getName()) != nullptr;
  }

  return false;
}

bool Resolve::isEnumType(const ast::TypeNode *type) const noexcept {
  type = desugarType(type);
  if (type == nullptr) {
    return false;
  }

  if (type->getKind() == ast::ASTNodeKind::NamedType) {
    const auto *named = static_cast<const ast::NamedTypeNode *>(type);
    return resolveEnumDecl(named->getName()) != nullptr;
  }

  return false;
}

const ast::StructDecl *Resolve::resolveStructFromType(const ast::TypeNode *type) const noexcept {
  if (type == nullptr) {
    return nullptr;
  }

  if (type->getKind() == ast::ASTNodeKind::NamedType) {
    const auto *named = static_cast<const ast::NamedTypeNode *>(type);
    return resolveStructDecl(named->getName());
  }

  return nullptr;
}

const ast::EnumDecl *Resolve::resolveEnumFromType(const ast::TypeNode *type) const noexcept {
  if (type == nullptr) {
    return nullptr;
  }

  if (type->getKind() == ast::ASTNodeKind::NamedType) {
    const auto *named = static_cast<const ast::NamedTypeNode *>(type);
    return resolveEnumDecl(named->getName());
  }

  return nullptr;
}

} // namespace sema
} // namespace veyra