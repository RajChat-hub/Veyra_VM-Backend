//===--- ConstraintSystem.h - Veyra Semantic Constraint System -------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public semantic constraint-system declarations for the Veyra compiler
// toolchain. This subsystem defines a lightweight but extensible constraint
// model used by semantic analysis for type relations, assignment validation,
// call argument matching, return checking, condition checking, and future
// inference-oriented flows. While Veyra v0.1 is explicitly typed, this layer
// provides a clean abstraction for collecting and solving semantic relations
// in a deterministic and diagnostics-friendly way.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_SEMA_CONSTRAINTSYSTEM_H
#define VEYRA_SEMA_CONSTRAINTSYSTEM_H

#include "veyra/AST/ASTNode.h"
#include "veyra/AST/Expr.h"
#include "veyra/AST/Type.h"
#include "veyra/Basic/StringRef.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace sema {

class TypeChecker;

//===----------------------------------------------------------------------===//
// Constraint kinds / states
//===----------------------------------------------------------------------===//

enum class ConstraintKind : std::uint8_t {
  Invalid = 0,

  TypeEquality,
  TypeCompatibility,
  Assignable,
  Castable,
  Callable,
  Condition,
  ReturnType,
  MemberAccess,
  Indexable
};

[[nodiscard]] const char *toString(ConstraintKind kind) noexcept;

enum class ConstraintStatus : std::uint8_t {
  Invalid = 0,
  Unchecked,
  Satisfied,
  Unsatisfied
};

[[nodiscard]] const char *toString(ConstraintStatus status) noexcept;

//===----------------------------------------------------------------------===//
// Constraint
//===----------------------------------------------------------------------===//

class Constraint final {
public:
  Constraint() = default;

  Constraint(ConstraintKind kind,
             const ast::ASTNode *anchorNode,
             const ast::TypeNode *lhsType,
             const ast::TypeNode *rhsType = nullptr) noexcept
      : Kind_(kind),
        AnchorNode_(anchorNode),
        LHS_(lhsType),
        RHS_(rhsType) {}

  [[nodiscard]] ConstraintKind getKind() const noexcept {
    return Kind_;
  }

  void setKind(ConstraintKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] ConstraintStatus getStatus() const noexcept {
    return Status_;
  }

  void setStatus(ConstraintStatus status) noexcept {
    Status_ = status;
  }

  [[nodiscard]] const ast::ASTNode *getAnchorNode() const noexcept {
    return AnchorNode_;
  }

  void setAnchorNode(const ast::ASTNode *node) noexcept {
    AnchorNode_ = node;
  }

  [[nodiscard]] const ast::TypeNode *getLHS() const noexcept {
    return LHS_;
  }

  void setLHS(const ast::TypeNode *type) noexcept {
    LHS_ = type;
  }

  [[nodiscard]] const ast::TypeNode *getRHS() const noexcept {
    return RHS_;
  }

  void setRHS(const ast::TypeNode *type) noexcept {
    RHS_ = type;
  }

  [[nodiscard]] basic::StringRef getMessage() const noexcept {
    return basic::StringRef(Message_);
  }

  void setMessage(basic::StringRef message) {
    Message_ = message.str();
  }

  [[nodiscard]] bool hasMessage() const noexcept {
    return !Message_.empty();
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Kind_ != ConstraintKind::Invalid;
  }

  [[nodiscard]] bool isBinaryRelation() const noexcept {
    switch (Kind_) {
    case ConstraintKind::TypeEquality:
    case ConstraintKind::TypeCompatibility:
    case ConstraintKind::Assignable:
    case ConstraintKind::Castable:
    case ConstraintKind::ReturnType:
      return true;
    default:
      return false;
    }
  }

private:
  ConstraintKind Kind_ = ConstraintKind::Invalid;
  ConstraintStatus Status_ = ConstraintStatus::Unchecked;
  const ast::ASTNode *AnchorNode_ = nullptr;
  const ast::TypeNode *LHS_ = nullptr;
  const ast::TypeNode *RHS_ = nullptr;
  std::string Message_;
};

//===----------------------------------------------------------------------===//
// Constraint result
//===----------------------------------------------------------------------===//

class ConstraintResult final {
public:
  ConstraintResult() = default;

  explicit ConstraintResult(bool success) noexcept
      : Success_(success) {}

  [[nodiscard]] bool succeeded() const noexcept {
    return Success_;
  }

  [[nodiscard]] bool failed() const noexcept {
    return !Success_;
  }

  void setSuccess(bool value) noexcept {
    Success_ = value;
  }

  [[nodiscard]] basic::StringRef getMessage() const noexcept {
    return basic::StringRef(Message_);
  }

  void setMessage(basic::StringRef message) {
    Message_ = message.str();
  }

  [[nodiscard]] bool hasMessage() const noexcept {
    return !Message_.empty();
  }

private:
  bool Success_ = false;
  std::string Message_;
};

//===----------------------------------------------------------------------===//
// Constraint system
//===----------------------------------------------------------------------===//

class ConstraintSystem final {
public:
  explicit ConstraintSystem(TypeChecker &typeChecker) noexcept
      : TypeChecker_(typeChecker) {}

  ConstraintSystem(const ConstraintSystem &) = delete;
  ConstraintSystem &operator=(const ConstraintSystem &) = delete;

  ConstraintSystem(ConstraintSystem &&) = delete;
  ConstraintSystem &operator=(ConstraintSystem &&) = delete;

  ~ConstraintSystem() = default;

  [[nodiscard]] TypeChecker &getTypeChecker() noexcept {
    return TypeChecker_;
  }

  [[nodiscard]] const TypeChecker &getTypeChecker() const noexcept {
    return TypeChecker_;
  }

  //===--------------------------------------------------------------------===//
  // Constraint storage
  //===--------------------------------------------------------------------===//

  void clear() noexcept {
    Constraints_.clear();
  }

  [[nodiscard]] bool empty() const noexcept {
    return Constraints_.empty();
  }

  [[nodiscard]] std::size_t size() const noexcept {
    return Constraints_.size();
  }

  [[nodiscard]] const std::vector<Constraint> &getConstraints() const noexcept {
    return Constraints_;
  }

  [[nodiscard]] std::vector<Constraint> &getConstraints() noexcept {
    return Constraints_;
  }

  void addConstraint(const Constraint &constraint) {
    Constraints_.push_back(constraint);
  }

  void addConstraint(Constraint &&constraint) {
    Constraints_.push_back(std::move(constraint));
  }

  [[nodiscard]] Constraint &emplaceConstraint(ConstraintKind kind,
                                              const ast::ASTNode *anchorNode,
                                              const ast::TypeNode *lhsType,
                                              const ast::TypeNode *rhsType = nullptr) {
    Constraints_.emplace_back(kind, anchorNode, lhsType, rhsType);
    return Constraints_.back();
  }

  //===--------------------------------------------------------------------===//
  // Common semantic relation builders
  //===--------------------------------------------------------------------===//

  [[nodiscard]] Constraint &addTypeEqualityConstraint(const ast::ASTNode *anchorNode,
                                                      const ast::TypeNode *lhsType,
                                                      const ast::TypeNode *rhsType) {
    return emplaceConstraint(ConstraintKind::TypeEquality,
                             anchorNode,
                             lhsType,
                             rhsType);
  }

  [[nodiscard]] Constraint &addCompatibilityConstraint(const ast::ASTNode *anchorNode,
                                                       const ast::TypeNode *lhsType,
                                                       const ast::TypeNode *rhsType) {
    return emplaceConstraint(ConstraintKind::TypeCompatibility,
                             anchorNode,
                             lhsType,
                             rhsType);
  }

  [[nodiscard]] Constraint &addAssignableConstraint(const ast::ASTNode *anchorNode,
                                                    const ast::TypeNode *targetType,
                                                    const ast::TypeNode *valueType) {
    return emplaceConstraint(ConstraintKind::Assignable,
                             anchorNode,
                             targetType,
                             valueType);
  }

  [[nodiscard]] Constraint &addCastableConstraint(const ast::ASTNode *anchorNode,
                                                  const ast::TypeNode *sourceType,
                                                  const ast::TypeNode *targetType) {
    return emplaceConstraint(ConstraintKind::Castable,
                             anchorNode,
                             sourceType,
                             targetType);
  }

  [[nodiscard]] Constraint &addConditionConstraint(const ast::ASTNode *anchorNode,
                                                   const ast::TypeNode *conditionType) {
    return emplaceConstraint(ConstraintKind::Condition,
                             anchorNode,
                             conditionType,
                             nullptr);
  }

  [[nodiscard]] Constraint &addReturnConstraint(const ast::ASTNode *anchorNode,
                                                const ast::TypeNode *expectedReturnType,
                                                const ast::TypeNode *actualReturnType) {
    return emplaceConstraint(ConstraintKind::ReturnType,
                             anchorNode,
                             expectedReturnType,
                             actualReturnType);
  }

  [[nodiscard]] Constraint &addCallableConstraint(const ast::ASTNode *anchorNode,
                                                  const ast::TypeNode *calleeType) {
    return emplaceConstraint(ConstraintKind::Callable,
                             anchorNode,
                             calleeType,
                             nullptr);
  }

  [[nodiscard]] Constraint &addMemberAccessConstraint(const ast::ASTNode *anchorNode,
                                                      const ast::TypeNode *baseType) {
    return emplaceConstraint(ConstraintKind::MemberAccess,
                             anchorNode,
                             baseType,
                             nullptr);
  }

  [[nodiscard]] Constraint &addIndexableConstraint(const ast::ASTNode *anchorNode,
                                                   const ast::TypeNode *baseType,
                                                   const ast::TypeNode *indexType) {
    return emplaceConstraint(ConstraintKind::Indexable,
                             anchorNode,
                             baseType,
                             indexType);
  }

  //===--------------------------------------------------------------------===//
  // Solving
  //===--------------------------------------------------------------------===//

  [[nodiscard]] ConstraintResult solve();
  [[nodiscard]] ConstraintResult solveConstraint(Constraint &constraint);

  [[nodiscard]] std::size_t getSatisfiedCount() const noexcept;
  [[nodiscard]] std::size_t getUnsatisfiedCount() const noexcept;
  [[nodiscard]] std::size_t getUncheckedCount() const noexcept;

private:
  [[nodiscard]] ConstraintResult solveTypeEquality(Constraint &constraint);
  [[nodiscard]] ConstraintResult solveTypeCompatibility(Constraint &constraint);
  [[nodiscard]] ConstraintResult solveAssignable(Constraint &constraint);
  [[nodiscard]] ConstraintResult solveCastable(Constraint &constraint);
  [[nodiscard]] ConstraintResult solveCallable(Constraint &constraint);
  [[nodiscard]] ConstraintResult solveCondition(Constraint &constraint);
  [[nodiscard]] ConstraintResult solveReturnType(Constraint &constraint);
  [[nodiscard]] ConstraintResult solveMemberAccess(Constraint &constraint);
  [[nodiscard]] ConstraintResult solveIndexable(Constraint &constraint);

private:
  TypeChecker &TypeChecker_;
  std::vector<Constraint> Constraints_;
};

} // namespace sema
} // namespace veyra

#endif // VEYRA_SEMA_CONSTRAINTSYSTEM_H