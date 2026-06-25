//===--- ASTNode.cpp - Base AST Node Definitions --------------------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation of base AST node support for the Veyra compiler toolchain.
// This file provides AST node category/kind naming, kind classification
// helpers, and diagnostic/debug-friendly formatting utilities used by parsing,
// semantic analysis, diagnostics, constant evaluation, and later VIR lowering.
//
//===----------------------------------------------------------------------===//

#include "veyra/AST/ASTNode.h"

#include <sstream>

namespace veyra {
namespace ast {

const char *toString(ASTNodeCategory category) noexcept {
  switch (category) {
    case ASTNodeCategory::Invalid:
      return "Invalid";
    case ASTNodeCategory::Decl:
      return "Decl";
    case ASTNodeCategory::Stmt:
      return "Stmt";
    case ASTNodeCategory::Expr:
      return "Expr";
    case ASTNodeCategory::Type:
      return "Type";
  }

  return "Invalid";
}

const char *toString(ASTNodeKind kind) noexcept {
  switch (kind) {
    case ASTNodeKind::Invalid:
      return "Invalid";

    case ASTNodeKind::ModuleDecl:
      return "ModuleDecl";
    case ASTNodeKind::ImportDecl:
      return "ImportDecl";
    case ASTNodeKind::TypeAliasDecl:
      return "TypeAliasDecl";
    case ASTNodeKind::ConstDecl:
      return "ConstDecl";
    case ASTNodeKind::FuncDecl:
      return "FuncDecl";
    case ASTNodeKind::StructDecl:
      return "StructDecl";
    case ASTNodeKind::EnumDecl:
      return "EnumDecl";
    case ASTNodeKind::FieldDecl:
      return "FieldDecl";
    case ASTNodeKind::ParamDecl:
      return "ParamDecl";

    case ASTNodeKind::BlockStmt:
      return "BlockStmt";
    case ASTNodeKind::IfStmt:
      return "IfStmt";
    case ASTNodeKind::WhileStmt:
      return "WhileStmt";
    case ASTNodeKind::ForStmt:
      return "ForStmt";
    case ASTNodeKind::ReturnStmt:
      return "ReturnStmt";
    case ASTNodeKind::BreakStmt:
      return "BreakStmt";
    case ASTNodeKind::ContinueStmt:
      return "ContinueStmt";
    case ASTNodeKind::ExprStmt:
      return "ExprStmt";
    case ASTNodeKind::LetStmt:
      return "LetStmt";
    case ASTNodeKind::VarStmt:
      return "VarStmt";

    case ASTNodeKind::NameExpr:
      return "NameExpr";
    case ASTNodeKind::LiteralExpr:
      return "LiteralExpr";
    case ASTNodeKind::UnaryExpr:
      return "UnaryExpr";
    case ASTNodeKind::BinaryExpr:
      return "BinaryExpr";
    case ASTNodeKind::AssignExpr:
      return "AssignExpr";
    case ASTNodeKind::CallExpr:
      return "CallExpr";
    case ASTNodeKind::MemberExpr:
      return "MemberExpr";
    case ASTNodeKind::IndexExpr:
      return "IndexExpr";
    case ASTNodeKind::CastExpr:
      return "CastExpr";
    case ASTNodeKind::StructInitExpr:
      return "StructInitExpr";
    case ASTNodeKind::ArrayExpr:
      return "ArrayExpr";
    case ASTNodeKind::SizeofExpr:
      return "SizeofExpr";

    case ASTNodeKind::BuiltinType:
      return "BuiltinType";
    case ASTNodeKind::NamedType:
      return "NamedType";
    case ASTNodeKind::PointerType:
      return "PointerType";
    case ASTNodeKind::ArrayType:
      return "ArrayType";
    case ASTNodeKind::FunctionType:
      return "FunctionType";
  }

  return "Invalid";
}

bool isDeclKind(ASTNodeKind kind) noexcept {
  switch (kind) {
    case ASTNodeKind::ModuleDecl:
    case ASTNodeKind::ImportDecl:
    case ASTNodeKind::TypeAliasDecl:
    case ASTNodeKind::ConstDecl:
    case ASTNodeKind::FuncDecl:
    case ASTNodeKind::StructDecl:
    case ASTNodeKind::EnumDecl:
    case ASTNodeKind::FieldDecl:
    case ASTNodeKind::ParamDecl:
      return true;

    default:
      return false;
  }
}

bool isStmtKind(ASTNodeKind kind) noexcept {
  switch (kind) {
    case ASTNodeKind::BlockStmt:
    case ASTNodeKind::IfStmt:
    case ASTNodeKind::WhileStmt:
    case ASTNodeKind::ForStmt:
    case ASTNodeKind::ReturnStmt:
    case ASTNodeKind::BreakStmt:
    case ASTNodeKind::ContinueStmt:
    case ASTNodeKind::ExprStmt:
    case ASTNodeKind::LetStmt:
    case ASTNodeKind::VarStmt:
      return true;

    default:
      return false;
  }
}

bool isExprKind(ASTNodeKind kind) noexcept {
  switch (kind) {
    case ASTNodeKind::NameExpr:
    case ASTNodeKind::LiteralExpr:
    case ASTNodeKind::UnaryExpr:
    case ASTNodeKind::BinaryExpr:
    case ASTNodeKind::AssignExpr:
    case ASTNodeKind::CallExpr:
    case ASTNodeKind::MemberExpr:
    case ASTNodeKind::IndexExpr:
    case ASTNodeKind::CastExpr:
    case ASTNodeKind::StructInitExpr:
    case ASTNodeKind::ArrayExpr:
    case ASTNodeKind::SizeofExpr:
      return true;

    default:
      return false;
  }
}

bool isTypeKind(ASTNodeKind kind) noexcept {
  switch (kind) {
    case ASTNodeKind::BuiltinType:
    case ASTNodeKind::NamedType:
    case ASTNodeKind::PointerType:
    case ASTNodeKind::ArrayType:
    case ASTNodeKind::FunctionType:
      return true;

    default:
      return false;
  }
}

std::string formatNodeIdentity(const ASTNode &node) {
  std::ostringstream out;

  out << toString(node.getKind())
      << " [category=" << toString(node.getCategory()) << "]";

  if (node.getSourceRange().isValid()) {
    out << " @ " << basic::toString(node.getSourceRange());
  } else if (node.getBeginLoc().isValid()) {
    out << " @ " << basic::toString(node.getBeginLoc());
  }

  return out.str();
}

} // namespace ast
} // namespace veyra