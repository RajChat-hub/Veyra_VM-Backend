//===--- SymbolTable.cpp - Veyra Semantic Symbol Table --------------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Semantic symbol-table support for the Veyra compiler toolchain.
//
//===----------------------------------------------------------------------===//

#include "veyra/Sema/SymbolTable.h"

namespace veyra {
namespace sema {

const char *toString(SymbolKind kind) noexcept {
  switch (kind) {
  case SymbolKind::Invalid:
    return "Invalid";
  case SymbolKind::Module:
    return "Module";
  case SymbolKind::Import:
    return "Import";
  case SymbolKind::TypeAlias:
    return "TypeAlias";
  case SymbolKind::Struct:
    return "Struct";
  case SymbolKind::Enum:
    return "Enum";
  case SymbolKind::Field:
    return "Field";
  case SymbolKind::Function:
    return "Function";
  case SymbolKind::Parameter:
    return "Parameter";
  case SymbolKind::Constant:
    return "Constant";
  case SymbolKind::ImmutableLocal:
    return "ImmutableLocal";
  case SymbolKind::MutableLocal:
    return "MutableLocal";
  }

  return "Invalid";
}

const char *toString(SymbolScopeKind kind) noexcept {
  switch (kind) {
  case SymbolScopeKind::Invalid:
    return "Invalid";
  case SymbolScopeKind::Global:
    return "Global";
  case SymbolScopeKind::Module:
    return "Module";
  case SymbolScopeKind::Function:
    return "Function";
  case SymbolScopeKind::Block:
    return "Block";
  case SymbolScopeKind::Struct:
    return "Struct";
  case SymbolScopeKind::Enum:
    return "Enum";
  }

  return "Invalid";
}

SymbolKind classifyDeclSymbolKind(const ast::Decl &decl) noexcept {
  using ast::ASTNodeKind;

  switch (decl.getKind()) {
  case ASTNodeKind::ModuleDecl:
    return SymbolKind::Module;
  case ASTNodeKind::ImportDecl:
    return SymbolKind::Import;
  case ASTNodeKind::TypeAliasDecl:
    return SymbolKind::TypeAlias;
  case ASTNodeKind::ConstDecl:
    return SymbolKind::Constant;
  case ASTNodeKind::FuncDecl:
    return SymbolKind::Function;
  case ASTNodeKind::StructDecl:
    return SymbolKind::Struct;
  case ASTNodeKind::EnumDecl:
    return SymbolKind::Enum;
  case ASTNodeKind::FieldDecl:
    return SymbolKind::Field;
  case ASTNodeKind::ParamDecl:
    return SymbolKind::Parameter;

  default:
    break;
  }

  return SymbolKind::Invalid;
}

} // namespace sema
} // namespace veyra