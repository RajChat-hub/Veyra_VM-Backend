//===--- Expr.h - Veyra Expression AST Nodes ------------------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public expression AST node declarations for the Veyra compiler toolchain.
// This subsystem defines the stable expression hierarchy used by parsing,
// semantic analysis, diagnostics, constant evaluation, and later VIR lowering.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_AST_EXPR_H
#define VEYRA_AST_EXPR_H

#include "veyra/AST/ASTNode.h"
#include "veyra/Basic/StringRef.h"
#include "veyra/Lex/Token.h"

#include <memory>
#include <string>
#include <vector>

namespace veyra {
namespace ast {

class TypeNode;

//===----------------------------------------------------------------------===//
// Literal helpers
//===----------------------------------------------------------------------===//

enum class LiteralKind : std::uint8_t {
  Invalid = 0,
  Integer,
  Float,
  Boolean,
  String
};

enum class UnaryOperatorKind : std::uint8_t {
  Invalid = 0,
  Plus,
  Minus,
  LogicalNot,
  AddressOf,
  Dereference
};

enum class BinaryOperatorKind : std::uint8_t {
  Invalid = 0,

  Add,
  Sub,
  Mul,
  Div,
  Mod,

  Equal,
  NotEqual,
  Less,
  LessEqual,
  Greater,
  GreaterEqual,

  LogicalAnd,
  LogicalOr
};

[[nodiscard]] const char *toString(LiteralKind kind) noexcept;
[[nodiscard]] const char *toString(UnaryOperatorKind kind) noexcept;
[[nodiscard]] const char *toString(BinaryOperatorKind kind) noexcept;

[[nodiscard]] UnaryOperatorKind unaryOperatorFromToken(lex::TokenKind kind) noexcept;
[[nodiscard]] BinaryOperatorKind binaryOperatorFromToken(lex::TokenKind kind) noexcept;

//===----------------------------------------------------------------------===//
// Name expression
//===----------------------------------------------------------------------===//

class NameExpr final : public Expr {
public:
  NameExpr(basic::SourceRange range,
           basic::StringRef name) noexcept
      : Expr(ASTNodeKind::NameExpr, range),
        Name_(name.str()) {}

  [[nodiscard]] basic::StringRef getName() const noexcept {
    return basic::StringRef(Name_);
  }

  void setName(basic::StringRef name) {
    Name_ = name.str();
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::NameExpr;
  }

private:
  std::string Name_;
};

//===----------------------------------------------------------------------===//
// Literal expression
//===----------------------------------------------------------------------===//

class LiteralExpr final : public Expr {
public:
  LiteralExpr(basic::SourceRange range,
              LiteralKind literalKind,
              basic::StringRef rawText) noexcept
      : Expr(ASTNodeKind::LiteralExpr, range),
        Kind_(literalKind),
        RawText_(rawText.str()) {}

  [[nodiscard]] LiteralKind getLiteralKind() const noexcept {
    return Kind_;
  }

  void setLiteralKind(LiteralKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] basic::StringRef getRawText() const noexcept {
    return basic::StringRef(RawText_);
  }

  [[nodiscard]] basic::StringRef getLiteralText() const noexcept {
    return getRawText();
  }

  void setRawText(basic::StringRef text) {
    RawText_ = text.str();
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::LiteralExpr;
  }

private:
  LiteralKind Kind_ = LiteralKind::Invalid;
  std::string RawText_;
};

//===----------------------------------------------------------------------===//
// Unary expression
//===----------------------------------------------------------------------===//

class UnaryExpr final : public Expr {
public:
  UnaryExpr(basic::SourceRange range,
            UnaryOperatorKind opKind,
            std::unique_ptr<Expr> operand) noexcept
      : Expr(ASTNodeKind::UnaryExpr, range),
        OpKind_(opKind),
        Operand_(std::move(operand)) {}

  [[nodiscard]] UnaryOperatorKind getOperatorKind() const noexcept {
    return OpKind_;
  }

  [[nodiscard]] UnaryOperatorKind getOperator() const noexcept {
    return getOperatorKind();
  }

  void setOperatorKind(UnaryOperatorKind opKind) noexcept {
    OpKind_ = opKind;
  }

  [[nodiscard]] const Expr *getOperand() const noexcept {
    return Operand_.get();
  }

  [[nodiscard]] Expr *getOperand() noexcept {
    return Operand_.get();
  }

  void setOperand(std::unique_ptr<Expr> operand) noexcept {
    Operand_ = std::move(operand);
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::UnaryExpr;
  }

private:
  UnaryOperatorKind OpKind_ = UnaryOperatorKind::Invalid;
  std::unique_ptr<Expr> Operand_;
};

//===----------------------------------------------------------------------===//
// Binary expression
//===----------------------------------------------------------------------===//

class BinaryExpr final : public Expr {
public:
  BinaryExpr(basic::SourceRange range,
             BinaryOperatorKind opKind,
             std::unique_ptr<Expr> lhs,
             std::unique_ptr<Expr> rhs) noexcept
      : Expr(ASTNodeKind::BinaryExpr, range),
        OpKind_(opKind),
        LHS_(std::move(lhs)),
        RHS_(std::move(rhs)) {}

  [[nodiscard]] BinaryOperatorKind getOperatorKind() const noexcept {
    return OpKind_;
  }

  [[nodiscard]] BinaryOperatorKind getOperator() const noexcept {
    return getOperatorKind();
  }

  void setOperatorKind(BinaryOperatorKind opKind) noexcept {
    OpKind_ = opKind;
  }

  [[nodiscard]] const Expr *getLHS() const noexcept {
    return LHS_.get();
  }

  [[nodiscard]] Expr *getLHS() noexcept {
    return LHS_.get();
  }

  [[nodiscard]] Expr *getTarget() noexcept {
    return LHS_.get();
  }

  [[nodiscard]] const Expr *getTarget() const noexcept {
    return LHS_.get();
  }

  void setLHS(std::unique_ptr<Expr> lhs) noexcept {
    LHS_ = std::move(lhs);
  }

  [[nodiscard]] const Expr *getRHS() const noexcept {
    return RHS_.get();
  }

  [[nodiscard]] Expr *getRHS() noexcept {
    return RHS_.get();
  }

  void setRHS(std::unique_ptr<Expr> rhs) noexcept {
    RHS_ = std::move(rhs);
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::BinaryExpr;
  }

private:
  BinaryOperatorKind OpKind_ = BinaryOperatorKind::Invalid;
  std::unique_ptr<Expr> LHS_;
  std::unique_ptr<Expr> RHS_;
};

//===----------------------------------------------------------------------===//
// Assignment expression
//===----------------------------------------------------------------------===//

class AssignExpr final : public Expr {
public:
  AssignExpr(basic::SourceRange range,
             std::unique_ptr<Expr> lhs,
             std::unique_ptr<Expr> rhs) noexcept
      : Expr(ASTNodeKind::AssignExpr, range),
        LHS_(std::move(lhs)),
        RHS_(std::move(rhs)) {}

  [[nodiscard]] const Expr *getLHS() const noexcept {
    return LHS_.get();
  }

  [[nodiscard]] Expr *getLHS() noexcept {
    return LHS_.get();
  }

  void setLHS(std::unique_ptr<Expr> lhs) noexcept {
    LHS_ = std::move(lhs);
  }

  [[nodiscard]] const Expr *getRHS() const noexcept {
    return RHS_.get();
  }

  [[nodiscard]] Expr *getRHS() noexcept {
    return RHS_.get();
  }

  [[nodiscard]] Expr *getValue() noexcept {
    return RHS_.get();
  }

  [[nodiscard]] const Expr *getValue() const noexcept {
    return RHS_.get();
  }

  void setRHS(std::unique_ptr<Expr> rhs) noexcept {
    RHS_ = std::move(rhs);
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::AssignExpr;
  }

private:
  std::unique_ptr<Expr> LHS_;
  std::unique_ptr<Expr> RHS_;
};

//===----------------------------------------------------------------------===//
// Call expression
//===----------------------------------------------------------------------===//

class CallExpr final : public Expr {
public:
  CallExpr(basic::SourceRange range,
           std::unique_ptr<Expr> callee) noexcept
      : Expr(ASTNodeKind::CallExpr, range),
        Callee_(std::move(callee)) {}

  [[nodiscard]] const Expr *getCallee() const noexcept {
    return Callee_.get();
  }

  [[nodiscard]] Expr *getCallee() noexcept {
    return Callee_.get();
  }

  void setCallee(std::unique_ptr<Expr> callee) noexcept {
    Callee_ = std::move(callee);
  }

  [[nodiscard]] const std::vector<std::unique_ptr<Expr>> &getArguments() const noexcept {
    return Arguments_;
  }

  [[nodiscard]] std::vector<std::unique_ptr<Expr>> &getArguments() noexcept {
    return Arguments_;
  }

  [[nodiscard]] std::size_t getArgumentCount() const noexcept {
    return Arguments_.size();
  }

  [[nodiscard]] Expr *getArgument(std::size_t index) noexcept {
    return index < Arguments_.size() ? Arguments_[index].get() : nullptr;
  }

  [[nodiscard]] const Expr *getArgument(std::size_t index) const noexcept {
    return index < Arguments_.size() ? Arguments_[index].get() : nullptr;
  }

  void addArgument(std::unique_ptr<Expr> argument) {
    Arguments_.push_back(std::move(argument));
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::CallExpr;
  }

private:
  std::unique_ptr<Expr> Callee_;
  std::vector<std::unique_ptr<Expr>> Arguments_;
};

//===----------------------------------------------------------------------===//
// Member / index / cast expressions
//===----------------------------------------------------------------------===//

class MemberExpr final : public Expr {
public:
  MemberExpr(basic::SourceRange range,
             std::unique_ptr<Expr> base,
             basic::StringRef memberName) noexcept
      : Expr(ASTNodeKind::MemberExpr, range),
        Base_(std::move(base)),
        MemberName_(memberName.str()) {}

  [[nodiscard]] const Expr *getBase() const noexcept {
    return Base_.get();
  }

  [[nodiscard]] Expr *getBase() noexcept {
    return Base_.get();
  }

  void setBase(std::unique_ptr<Expr> base) noexcept {
    Base_ = std::move(base);
  }

  [[nodiscard]] basic::StringRef getMemberName() const noexcept {
    return basic::StringRef(MemberName_);
  }

  void setMemberName(basic::StringRef memberName) {
    MemberName_ = memberName.str();
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::MemberExpr;
  }

private:
  std::unique_ptr<Expr> Base_;
  std::string MemberName_;
};

class IndexExpr final : public Expr {
public:
  IndexExpr(basic::SourceRange range,
            std::unique_ptr<Expr> base,
            std::unique_ptr<Expr> index) noexcept
      : Expr(ASTNodeKind::IndexExpr, range),
        Base_(std::move(base)),
        Index_(std::move(index)) {}

  [[nodiscard]] const Expr *getBase() const noexcept {
    return Base_.get();
  }

  [[nodiscard]] Expr *getBase() noexcept {
    return Base_.get();
  }

  void setBase(std::unique_ptr<Expr> base) noexcept {
    Base_ = std::move(base);
  }

  [[nodiscard]] const Expr *getIndex() const noexcept {
    return Index_.get();
  }

  [[nodiscard]] Expr *getIndex() noexcept {
    return Index_.get();
  }

  void setIndex(std::unique_ptr<Expr> index) noexcept {
    Index_ = std::move(index);
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::IndexExpr;
  }

private:
  std::unique_ptr<Expr> Base_;
  std::unique_ptr<Expr> Index_;
};

class CastExpr final : public Expr {
public:
  CastExpr(basic::SourceRange range,
           std::unique_ptr<Expr> value,
           std::unique_ptr<TypeNode> targetType) noexcept
      : Expr(ASTNodeKind::CastExpr, range),
        Value_(std::move(value)),
        TargetType_(std::move(targetType)) {}

  [[nodiscard]] const Expr *getValue() const noexcept {
    return Value_.get();
  }

  [[nodiscard]] Expr *getValue() noexcept {
    return Value_.get();
  }

  void setValue(std::unique_ptr<Expr> value) noexcept {
    Value_ = std::move(value);
  }

  [[nodiscard]] const TypeNode *getTargetType() const noexcept {
    return TargetType_.get();
  }

  [[nodiscard]] TypeNode *getTargetType() noexcept {
    return TargetType_.get();
  }

  void setTargetType(std::unique_ptr<TypeNode> targetType) noexcept {
    TargetType_ = std::move(targetType);
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::CastExpr;
  }

private:
  std::unique_ptr<Expr> Value_;
  std::unique_ptr<TypeNode> TargetType_;
};

//===----------------------------------------------------------------------===//
// Struct / array construction expressions
//===----------------------------------------------------------------------===//

class StructInitExpr final : public Expr {
public:
  struct FieldInit final {
    std::string Name;
    std::unique_ptr<Expr> Value;

    FieldInit() = default;

    FieldInit(basic::StringRef name, std::unique_ptr<Expr> value) noexcept
        : Name(name.str()),
          Value(std::move(value)) {}
  };

  StructInitExpr(basic::SourceRange range,
                 basic::StringRef typeName) noexcept
      : Expr(ASTNodeKind::StructInitExpr, range),
        TypeName_(typeName.str()) {}

  [[nodiscard]] basic::StringRef getTypeName() const noexcept {
    return basic::StringRef(TypeName_);
  }

  [[nodiscard]] TypeNode *getStructType() noexcept {
    return nullptr;
  }

  [[nodiscard]] const TypeNode *getStructType() const noexcept {
    return nullptr;
  }

  void setTypeName(basic::StringRef typeName) {
    TypeName_ = typeName.str();
  }

  [[nodiscard]] const std::vector<FieldInit> &getFieldInits() const noexcept {
    return FieldInits_;
  }

  [[nodiscard]] std::vector<FieldInit> &getFieldInits() noexcept {
    return FieldInits_;
  }

  void addFieldInit(FieldInit fieldInit) {
    FieldInits_.push_back(std::move(fieldInit));
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::StructInitExpr;
  }

private:
  std::string TypeName_;
  std::vector<FieldInit> FieldInits_;
};

class ArrayExpr final : public Expr {
public:
  explicit ArrayExpr(basic::SourceRange range) noexcept
      : Expr(ASTNodeKind::ArrayExpr, range) {}

  [[nodiscard]] const std::vector<std::unique_ptr<Expr>> &getElements() const noexcept {
    return Elements_;
  }

  [[nodiscard]] std::vector<std::unique_ptr<Expr>> &getElements() noexcept {
    return Elements_;
  }

  [[nodiscard]] std::size_t getElementCount() const noexcept {
    return Elements_.size();
  }

  [[nodiscard]] Expr *getElement(std::size_t index) noexcept {
    return index < Elements_.size() ? Elements_[index].get() : nullptr;
  }

  [[nodiscard]] const Expr *getElement(std::size_t index) const noexcept {
    return index < Elements_.size() ? Elements_[index].get() : nullptr;
  }

  void addElement(std::unique_ptr<Expr> element) {
    Elements_.push_back(std::move(element));
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::ArrayExpr;
  }

private:
  std::vector<std::unique_ptr<Expr>> Elements_;
};

//===----------------------------------------------------------------------===//
// Sizeof expression
//===----------------------------------------------------------------------===//

class SizeofExpr final : public Expr {
public:
  SizeofExpr(basic::SourceRange range,
             std::unique_ptr<TypeNode> queriedType) noexcept
      : Expr(ASTNodeKind::SizeofExpr, range),
        QueriedType_(std::move(queriedType)) {}

  [[nodiscard]] const TypeNode *getQueriedType() const noexcept {
    return QueriedType_.get();
  }

  [[nodiscard]] TypeNode *getQueriedType() noexcept {
    return QueriedType_.get();
  }

  [[nodiscard]] TypeNode *getTypeNode() noexcept {
    return QueriedType_.get();
  }

  [[nodiscard]] const TypeNode *getTypeNode() const noexcept {
    return QueriedType_.get();
  }

  void setQueriedType(std::unique_ptr<TypeNode> queriedType) noexcept {
    QueriedType_ = std::move(queriedType);
  }

  static bool classof(const ASTNode *node) noexcept {
    return node != nullptr && node->getKind() == ASTNodeKind::SizeofExpr;
  }

private:
  std::unique_ptr<TypeNode> QueriedType_;
};

} // namespace ast
} // namespace veyra

#endif // VEYRA_AST_EXPR_H