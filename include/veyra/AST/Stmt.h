//===--- Stmt.h - Veyra Statement AST Nodes -------------------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public statement AST node declarations for the Veyra compiler toolchain.
// This subsystem defines the stable statement hierarchy used by parsing,
// semantic analysis, diagnostics, control-flow checking, and later VIR
// lowering.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_AST_STMT_H
#define VEYRA_AST_STMT_H

#include "veyra/AST/ASTNode.h"
#include "veyra/Basic/StringRef.h"

#include <memory>
#include <string>
#include <vector>

namespace veyra {
namespace ast {

class Expr;
class TypeNode;

//===----------------------------------------------------------------------===//
// Block statement
//===----------------------------------------------------------------------===//

class BlockStmt final : public Stmt {
public:
  explicit BlockStmt(basic::SourceRange range) noexcept
      : Stmt(ASTNodeKind::BlockStmt, range) {}

  [[nodiscard]] const std::vector<std::unique_ptr<Stmt>> &getStatements() const noexcept {
    return Statements_;
  }

  [[nodiscard]] std::vector<std::unique_ptr<Stmt>> &getStatements() noexcept {
    return Statements_;
  }

  [[nodiscard]] std::size_t getStmtCount() const noexcept {
    return Statements_.size();
  }

  [[nodiscard]] Stmt *getStmt(std::size_t index) noexcept {
    return index < Statements_.size() ? Statements_[index].get() : nullptr;
  }

  [[nodiscard]] const Stmt *getStmt(std::size_t index) const noexcept {
    return index < Statements_.size() ? Statements_[index].get() : nullptr;
  }

  void addStatement(std::unique_ptr<Stmt> stmt) {
    Statements_.push_back(std::move(stmt));
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::BlockStmt;
  }

private:
  std::vector<std::unique_ptr<Stmt>> Statements_;
};

//===----------------------------------------------------------------------===//
// Control-flow statements
//===----------------------------------------------------------------------===//

class IfStmt final : public Stmt {
public:
  IfStmt(basic::SourceRange range,
         std::unique_ptr<Expr> condition,
         std::unique_ptr<Stmt> thenBranch,
         std::unique_ptr<Stmt> elseBranch = nullptr) noexcept
      : Stmt(ASTNodeKind::IfStmt, range),
        Condition_(std::move(condition)),
        ThenBranch_(std::move(thenBranch)),
        ElseBranch_(std::move(elseBranch)) {}

  [[nodiscard]] const Expr *getCondition() const noexcept {
    return Condition_.get();
  }

  [[nodiscard]] Expr *getCondition() noexcept {
    return Condition_.get();
  }

  void setCondition(std::unique_ptr<Expr> condition) noexcept {
    Condition_ = std::move(condition);
  }

  [[nodiscard]] const Stmt *getThenBranch() const noexcept {
    return ThenBranch_.get();
  }

  [[nodiscard]] Stmt *getThenBranch() noexcept {
    return ThenBranch_.get();
  }

  [[nodiscard]] Stmt *getThenBlock() noexcept {
    return ThenBranch_.get();
  }

  [[nodiscard]] const Stmt *getThenBlock() const noexcept {
    return ThenBranch_.get();
  }

  void setThenBranch(std::unique_ptr<Stmt> thenBranch) noexcept {
    ThenBranch_ = std::move(thenBranch);
  }

  [[nodiscard]] const Stmt *getElseBranch() const noexcept {
    return ElseBranch_.get();
  }

  [[nodiscard]] Stmt *getElseBranch() noexcept {
    return ElseBranch_.get();
  }

  [[nodiscard]] Stmt *getElseClause() noexcept {
    return ElseBranch_.get();
  }

  [[nodiscard]] const Stmt *getElseClause() const noexcept {
    return ElseBranch_.get();
  }

  void setElseBranch(std::unique_ptr<Stmt> elseBranch) noexcept {
    ElseBranch_ = std::move(elseBranch);
  }

  [[nodiscard]] bool hasElseBranch() const noexcept {
    return static_cast<bool>(ElseBranch_);
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::IfStmt;
  }

private:
  std::unique_ptr<Expr> Condition_;
  std::unique_ptr<Stmt> ThenBranch_;
  std::unique_ptr<Stmt> ElseBranch_;
};

class WhileStmt final : public Stmt {
public:
  WhileStmt(basic::SourceRange range,
            std::unique_ptr<Expr> condition,
            std::unique_ptr<Stmt> body) noexcept
      : Stmt(ASTNodeKind::WhileStmt, range),
        Condition_(std::move(condition)),
        Body_(std::move(body)) {}

  [[nodiscard]] const Expr *getCondition() const noexcept {
    return Condition_.get();
  }

  [[nodiscard]] Expr *getCondition() noexcept {
    return Condition_.get();
  }

  void setCondition(std::unique_ptr<Expr> condition) noexcept {
    Condition_ = std::move(condition);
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

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::WhileStmt;
  }

private:
  std::unique_ptr<Expr> Condition_;
  std::unique_ptr<Stmt> Body_;
};

class ForStmt final : public Stmt {
public:
  ForStmt(basic::SourceRange range,
          basic::StringRef iterationName,
          std::unique_ptr<Expr> iterableExpr,
          std::unique_ptr<Stmt> body) noexcept
      : Stmt(ASTNodeKind::ForStmt, range),
        IterationName_(iterationName.str()),
        IterableExpr_(std::move(iterableExpr)),
        Body_(std::move(body)) {}

  [[nodiscard]] basic::StringRef getIterationName() const noexcept {
    return basic::StringRef(IterationName_);
  }

  void setIterationName(basic::StringRef name) {
    IterationName_ = name.str();
  }

  [[nodiscard]] const Expr *getIterableExpr() const noexcept {
    return IterableExpr_.get();
  }

  [[nodiscard]] Expr *getIterableExpr() noexcept {
    return IterableExpr_.get();
  }

  [[nodiscard]] Expr *getRangeExpr() noexcept {
    return IterableExpr_.get();
  }

  [[nodiscard]] const Expr *getRangeExpr() const noexcept {
    return IterableExpr_.get();
  }

  void setIterableExpr(std::unique_ptr<Expr> expr) noexcept {
    IterableExpr_ = std::move(expr);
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

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::ForStmt;
  }

private:
  std::string IterationName_;
  std::unique_ptr<Expr> IterableExpr_;
  std::unique_ptr<Stmt> Body_;
};

//===----------------------------------------------------------------------===//
// Jump / terminal statements
//===----------------------------------------------------------------------===//

class ReturnStmt final : public Stmt {
public:
  ReturnStmt(basic::SourceRange range,
             std::unique_ptr<Expr> value = nullptr) noexcept
      : Stmt(ASTNodeKind::ReturnStmt, range),
        Value_(std::move(value)) {}

  [[nodiscard]] const Expr *getValue() const noexcept {
    return Value_.get();
  }

  [[nodiscard]] Expr *getValue() noexcept {
    return Value_.get();
  }

  void setValue(std::unique_ptr<Expr> value) noexcept {
    Value_ = std::move(value);
  }

  [[nodiscard]] bool hasValue() const noexcept {
    return static_cast<bool>(Value_);
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::ReturnStmt;
  }

private:
  std::unique_ptr<Expr> Value_;
};

class BreakStmt final : public Stmt {
public:
  explicit BreakStmt(basic::SourceRange range) noexcept
      : Stmt(ASTNodeKind::BreakStmt, range) {}

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::BreakStmt;
  }
};

class ContinueStmt final : public Stmt {
public:
  explicit ContinueStmt(basic::SourceRange range) noexcept
      : Stmt(ASTNodeKind::ContinueStmt, range) {}

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::ContinueStmt;
  }
};

//===----------------------------------------------------------------------===//
// Expression statement
//===----------------------------------------------------------------------===//

class ExprStmt final : public Stmt {
public:
  ExprStmt(basic::SourceRange range,
           std::unique_ptr<Expr> expr) noexcept
      : Stmt(ASTNodeKind::ExprStmt, range),
        Expr_(std::move(expr)) {}

  [[nodiscard]] const Expr *getExpr() const noexcept {
    return Expr_.get();
  }

  [[nodiscard]] Expr *getExpr() noexcept {
    return Expr_.get();
  }

  void setExpr(std::unique_ptr<Expr> expr) noexcept {
    Expr_ = std::move(expr);
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::ExprStmt;
  }

private:
  std::unique_ptr<Expr> Expr_;
};

//===----------------------------------------------------------------------===//
// Local variable statements
//===----------------------------------------------------------------------===//

class LetStmt final : public Stmt {
public:
  LetStmt(basic::SourceRange range,
          basic::StringRef name,
          std::unique_ptr<TypeNode> type,
          std::unique_ptr<Expr> initializer) noexcept
      : Stmt(ASTNodeKind::LetStmt, range),
        Name_(name.str()),
        Type_(std::move(type)),
        Initializer_(std::move(initializer)) {}

  [[nodiscard]] basic::StringRef getName() const noexcept {
    return basic::StringRef(Name_);
  }

  void setName(basic::StringRef name) {
    Name_ = name.str();
  }

  [[nodiscard]] const TypeNode *getType() const noexcept {
    return Type_.get();
  }

  [[nodiscard]] TypeNode *getType() noexcept {
    return Type_.get();
  }

  void setType(std::unique_ptr<TypeNode> type) noexcept {
    Type_ = std::move(type);
  }

  [[nodiscard]] bool hasType() const noexcept {
    return static_cast<bool>(Type_);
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

  [[nodiscard]] bool hasInitializer() const noexcept {
    return static_cast<bool>(Initializer_);
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::LetStmt;
  }

private:
  std::string Name_;
  std::unique_ptr<TypeNode> Type_;
  std::unique_ptr<Expr> Initializer_;
};

class VarStmt final : public Stmt {
public:
  VarStmt(basic::SourceRange range,
          basic::StringRef name,
          std::unique_ptr<TypeNode> type,
          std::unique_ptr<Expr> initializer) noexcept
      : Stmt(ASTNodeKind::VarStmt, range),
        Name_(name.str()),
        Type_(std::move(type)),
        Initializer_(std::move(initializer)) {}

  [[nodiscard]] basic::StringRef getName() const noexcept {
    return basic::StringRef(Name_);
  }

  void setName(basic::StringRef name) {
    Name_ = name.str();
  }

  [[nodiscard]] const TypeNode *getType() const noexcept {
    return Type_.get();
  }

  [[nodiscard]] TypeNode *getType() noexcept {
    return Type_.get();
  }

  void setType(std::unique_ptr<TypeNode> type) noexcept {
    Type_ = std::move(type);
  }

  [[nodiscard]] bool hasType() const noexcept {
    return static_cast<bool>(Type_);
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

  [[nodiscard]] bool hasInitializer() const noexcept {
    return static_cast<bool>(Initializer_);
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::VarStmt;
  }

private:
  std::string Name_;
  std::unique_ptr<TypeNode> Type_;
  std::unique_ptr<Expr> Initializer_;
};

} // namespace ast
} // namespace veyra

#endif // VEYRA_AST_STMT_H