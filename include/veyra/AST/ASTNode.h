//===--- ASTNode.h - Base AST Node Definitions ----------------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public base AST node declarations for the Veyra compiler toolchain. This
// subsystem defines the stable root AST hierarchy used by parsing, semantic
// analysis, diagnostics, constant evaluation, and later VIR lowering.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_AST_ASTNODE_H
#define VEYRA_AST_ASTNODE_H

#include "veyra/Basic/SourceLocation.h"

#include <cstdint>
#include <string>

namespace veyra {
namespace ast {

enum class ASTNodeCategory : std::uint8_t {
  Invalid = 0,
  Decl,
  Stmt,
  Expr,
  Type
};

enum class ASTNodeKind : std::uint16_t {
  Invalid = 0,

  // Decls
  ModuleDecl,
  ImportDecl,
  TypeAliasDecl,
  ConstDecl,
  FuncDecl,
  StructDecl,
  EnumDecl,
  FieldDecl,
  ParamDecl,

  // Stmts
  BlockStmt,
  IfStmt,
  WhileStmt,
  ForStmt,
  ReturnStmt,
  BreakStmt,
  ContinueStmt,
  ExprStmt,
  LetStmt,
  VarStmt,

  // Exprs
  NameExpr,
  LiteralExpr,
  UnaryExpr,
  BinaryExpr,
  AssignExpr,
  CallExpr,
  MemberExpr,
  IndexExpr,
  CastExpr,
  StructInitExpr,
  ArrayExpr,
  SizeofExpr,

  // Types
  BuiltinType,
  NamedType,
  PointerType,
  ArrayType,
  FunctionType
};

using DeclKind = ASTNodeKind;
using StmtKind = ASTNodeKind;
using ExprKind = ASTNodeKind;
using TypeNodeKind = ASTNodeKind;

class ASTNode {
public:
  ASTNode(ASTNodeCategory category,
          ASTNodeKind kind,
          basic::SourceRange range) noexcept
      : Category_(category), Kind_(kind), Range_(range) {}

  virtual ~ASTNode() = default;

  ASTNode(const ASTNode &) = delete;
  ASTNode &operator=(const ASTNode &) = delete;

  [[nodiscard]] ASTNodeCategory getCategory() const noexcept {
    return Category_;
  }

  [[nodiscard]] ASTNodeKind getKind() const noexcept {
    return Kind_;
  }

  [[nodiscard]] const basic::SourceRange &getSourceRange() const noexcept {
    return Range_;
  }

  void setSourceRange(basic::SourceRange range) noexcept {
    Range_ = range;
  }

  [[nodiscard]] basic::SourceLocation getBeginLoc() const noexcept {
    return Range_.getBegin();
  }

  [[nodiscard]] basic::SourceLocation getEndLoc() const noexcept {
    return Range_.getEnd();
  }

  [[nodiscard]] bool isDecl() const noexcept {
    return Category_ == ASTNodeCategory::Decl;
  }

  [[nodiscard]] bool isStmt() const noexcept {
    return Category_ == ASTNodeCategory::Stmt;
  }

  [[nodiscard]] bool isExpr() const noexcept {
    return Category_ == ASTNodeCategory::Expr;
  }

  [[nodiscard]] bool isTypeNode() const noexcept {
    return Category_ == ASTNodeCategory::Type;
  }

private:
  ASTNodeCategory Category_ = ASTNodeCategory::Invalid;
  ASTNodeKind Kind_ = ASTNodeKind::Invalid;
  basic::SourceRange Range_;
};

class Decl : public ASTNode {
public:
  Decl(ASTNodeKind kind, basic::SourceRange range) noexcept
      : ASTNode(ASTNodeCategory::Decl, kind, range) {}

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getCategory() == ASTNodeCategory::Decl;
  }
};

class Stmt : public ASTNode {
public:
  Stmt(ASTNodeKind kind, basic::SourceRange range) noexcept
      : ASTNode(ASTNodeCategory::Stmt, kind, range) {}

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getCategory() == ASTNodeCategory::Stmt;
  }
};

class Expr : public ASTNode {
public:
  Expr(ASTNodeKind kind, basic::SourceRange range) noexcept
      : ASTNode(ASTNodeCategory::Expr, kind, range) {}

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getCategory() == ASTNodeCategory::Expr;
  }
};

class TypeNode : public ASTNode {
public:
  TypeNode(ASTNodeKind kind, basic::SourceRange range) noexcept
      : ASTNode(ASTNodeCategory::Type, kind, range) {}

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getCategory() == ASTNodeCategory::Type;
  }
};

[[nodiscard]] const char *toString(ASTNodeCategory category) noexcept;
[[nodiscard]] const char *toString(ASTNodeKind kind) noexcept;

[[nodiscard]] bool isDeclKind(ASTNodeKind kind) noexcept;
[[nodiscard]] bool isStmtKind(ASTNodeKind kind) noexcept;
[[nodiscard]] bool isExprKind(ASTNodeKind kind) noexcept;
[[nodiscard]] bool isTypeKind(ASTNodeKind kind) noexcept;

[[nodiscard]] inline bool isaDecl(const ASTNode *node) noexcept {
  return Decl::classof(node);
}

[[nodiscard]] inline bool isaStmt(const ASTNode *node) noexcept {
  return Stmt::classof(node);
}

[[nodiscard]] inline bool isaExpr(const ASTNode *node) noexcept {
  return Expr::classof(node);
}

[[nodiscard]] inline bool isaTypeNode(const ASTNode *node) noexcept {
  return TypeNode::classof(node);
}

[[nodiscard]] std::string formatNodeIdentity(const ASTNode &node);

} // namespace ast
} // namespace veyra

#endif // VEYRA_AST_ASTNODE_H