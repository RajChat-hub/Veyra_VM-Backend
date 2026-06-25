//===--- ConstraintSystem.cpp - Veyra Semantic Constraint System -----------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Semantic constraint-system implementation for the Veyra compiler toolchain.
//
//===----------------------------------------------------------------------===//

#include "veyra/Sema/ConstraintSystem.h"

#include "veyra/AST/Type.h"
#include "veyra/Sema/TypeChecker.h"

#include <string>

namespace veyra {
namespace sema {

namespace {

static ConstraintResult makeSuccessResult(basic::StringRef message = {}) {
  ConstraintResult result(true);
  if (!message.empty()) {
    result.setMessage(message);
  }
  return result;
}

static ConstraintResult makeFailureResult(basic::StringRef message) {
  ConstraintResult result(false);
  result.setMessage(message);
  return result;
}

} // namespace

const char *toString(ConstraintKind kind) noexcept {
  switch (kind) {
  case ConstraintKind::Invalid:
    return "Invalid";
  case ConstraintKind::TypeEquality:
    return "TypeEquality";
  case ConstraintKind::TypeCompatibility:
    return "TypeCompatibility";
  case ConstraintKind::Assignable:
    return "Assignable";
  case ConstraintKind::Castable:
    return "Castable";
  case ConstraintKind::Callable:
    return "Callable";
  case ConstraintKind::Condition:
    return "Condition";
  case ConstraintKind::ReturnType:
    return "ReturnType";
  case ConstraintKind::MemberAccess:
    return "MemberAccess";
  case ConstraintKind::Indexable:
    return "Indexable";
  }

  return "Invalid";
}

const char *toString(ConstraintStatus status) noexcept {
  switch (status) {
  case ConstraintStatus::Invalid:
    return "Invalid";
  case ConstraintStatus::Unchecked:
    return "Unchecked";
  case ConstraintStatus::Satisfied:
    return "Satisfied";
  case ConstraintStatus::Unsatisfied:
    return "Unsatisfied";
  }

  return "Invalid";
}

ConstraintResult ConstraintSystem::solve() {
  bool allSucceeded = true;
  std::string firstFailureMessage;

  for (Constraint &constraint : Constraints_) {
    ConstraintResult result = solveConstraint(constraint);
    if (result.failed()) {
      allSucceeded = false;
      if (firstFailureMessage.empty() && result.hasMessage()) {
        firstFailureMessage = result.getMessage().str();
      }
    }
  }

  ConstraintResult finalResult(allSucceeded);
  if (!allSucceeded && !firstFailureMessage.empty()) {
    finalResult.setMessage(firstFailureMessage);
  }
  return finalResult;
}

ConstraintResult ConstraintSystem::solveConstraint(Constraint &constraint) {
  if (!constraint.isValid()) {
    constraint.setStatus(ConstraintStatus::Unsatisfied);
    if (!constraint.hasMessage()) {
      constraint.setMessage("invalid constraint");
    }
    return makeFailureResult(constraint.getMessage());
  }

  ConstraintResult result;
  switch (constraint.getKind()) {
  case ConstraintKind::TypeEquality:
    result = solveTypeEquality(constraint);
    break;
  case ConstraintKind::TypeCompatibility:
    result = solveTypeCompatibility(constraint);
    break;
  case ConstraintKind::Assignable:
    result = solveAssignable(constraint);
    break;
  case ConstraintKind::Castable:
    result = solveCastable(constraint);
    break;
  case ConstraintKind::Callable:
    result = solveCallable(constraint);
    break;
  case ConstraintKind::Condition:
    result = solveCondition(constraint);
    break;
  case ConstraintKind::ReturnType:
    result = solveReturnType(constraint);
    break;
  case ConstraintKind::MemberAccess:
    result = solveMemberAccess(constraint);
    break;
  case ConstraintKind::Indexable:
    result = solveIndexable(constraint);
    break;
  case ConstraintKind::Invalid:
  default:
    constraint.setStatus(ConstraintStatus::Unsatisfied);
    constraint.setMessage("unknown constraint kind");
    return makeFailureResult(constraint.getMessage());
  }

  constraint.setStatus(result.succeeded() ? ConstraintStatus::Satisfied
                                          : ConstraintStatus::Unsatisfied);
  if (result.hasMessage()) {
    constraint.setMessage(result.getMessage());
  }
  return result;
}

std::size_t ConstraintSystem::getSatisfiedCount() const noexcept {
  std::size_t count = 0;
  for (const Constraint &constraint : Constraints_) {
    if (constraint.getStatus() == ConstraintStatus::Satisfied) {
      ++count;
    }
  }
  return count;
}

std::size_t ConstraintSystem::getUnsatisfiedCount() const noexcept {
  std::size_t count = 0;
  for (const Constraint &constraint : Constraints_) {
    if (constraint.getStatus() == ConstraintStatus::Unsatisfied) {
      ++count;
    }
  }
  return count;
}

std::size_t ConstraintSystem::getUncheckedCount() const noexcept {
  std::size_t count = 0;
  for (const Constraint &constraint : Constraints_) {
    if (constraint.getStatus() == ConstraintStatus::Unchecked) {
      ++count;
    }
  }
  return count;
}

ConstraintResult ConstraintSystem::solveTypeEquality(Constraint &constraint) {
  const ast::TypeNode *lhs = constraint.getLHS();
  const ast::TypeNode *rhs = constraint.getRHS();

  if (lhs == nullptr || rhs == nullptr) {
    return makeFailureResult("type equality constraint requires both lhs and rhs");
  }

  if (TypeChecker_.areTypesExactlyEqual(lhs, rhs)) {
    return makeSuccessResult("types are exactly equal");
  }

  return makeFailureResult("types are not exactly equal");
}

ConstraintResult ConstraintSystem::solveTypeCompatibility(Constraint &constraint) {
  const ast::TypeNode *lhs = constraint.getLHS();
  const ast::TypeNode *rhs = constraint.getRHS();

  if (lhs == nullptr || rhs == nullptr) {
    return makeFailureResult("type compatibility constraint requires both lhs and rhs");
  }

  if (TypeChecker_.areTypesCompatible(lhs, rhs)) {
    return makeSuccessResult("types are compatible");
  }

  return makeFailureResult("types are not compatible");
}

ConstraintResult ConstraintSystem::solveAssignable(Constraint &constraint) {
  const ast::TypeNode *targetType = constraint.getLHS();
  const ast::TypeNode *valueType = constraint.getRHS();

  if (targetType == nullptr || valueType == nullptr) {
    return makeFailureResult("assignable constraint requires target and value types");
  }

  if (TypeChecker_.isAssignable(targetType, valueType)) {
    return makeSuccessResult("assignment is valid");
  }

  return makeFailureResult("value is not assignable to target type");
}

ConstraintResult ConstraintSystem::solveCastable(Constraint &constraint) {
  const ast::TypeNode *sourceType = constraint.getLHS();
  const ast::TypeNode *targetType = constraint.getRHS();

  if (sourceType == nullptr || targetType == nullptr) {
    return makeFailureResult("castable constraint requires source and target types");
  }

  if (TypeChecker_.isCastAllowed(sourceType, targetType)) {
    return makeSuccessResult("cast is allowed");
  }

  return makeFailureResult("cast is not allowed");
}

ConstraintResult ConstraintSystem::solveCallable(Constraint &constraint) {
  const ast::TypeNode *calleeType = constraint.getLHS();
  if (calleeType == nullptr) {
    return makeFailureResult("callable constraint requires a callee type");
  }

  if (TypeChecker_.isFunctionType(calleeType)) {
    return makeSuccessResult("callee is callable");
  }

  return makeFailureResult("callee type is not callable");
}

ConstraintResult ConstraintSystem::solveCondition(Constraint &constraint) {
  const ast::TypeNode *conditionType = constraint.getLHS();
  if (conditionType == nullptr) {
    return makeFailureResult("condition constraint requires a condition type");
  }

  if (TypeChecker_.isConditionType(conditionType)) {
    return makeSuccessResult("condition type is valid");
  }

  return makeFailureResult("condition type is invalid");
}

ConstraintResult ConstraintSystem::solveReturnType(Constraint &constraint) {
  const ast::TypeNode *expectedType = constraint.getLHS();
  const ast::TypeNode *actualType = constraint.getRHS();

  if (expectedType == nullptr) {
    return makeFailureResult("return type constraint requires an expected type");
  }

  if (actualType == nullptr) {
    if (TypeChecker_.isVoidType(expectedType)) {
      return makeSuccessResult("void return matches function return type");
    }
    return makeFailureResult("missing return value for non-void function");
  }

  if (TypeChecker_.isAssignable(expectedType, actualType)) {
    return makeSuccessResult("return type matches");
  }

  return makeFailureResult("return value type does not match function return type");
}

ConstraintResult ConstraintSystem::solveMemberAccess(Constraint &constraint) {
  const ast::TypeNode *baseType = constraint.getLHS();
  if (baseType == nullptr) {
    return makeFailureResult("member access constraint requires a base type");
  }

  if (const auto *namedType = dynamic_cast<const ast::NamedTypeNode *>(baseType)) {
    if (!namedType->getName().empty()) {
      return makeSuccessResult("member access base type accepted");
    }
  }

  return makeFailureResult("member access requires a named aggregate type");
}

ConstraintResult ConstraintSystem::solveIndexable(Constraint &constraint) {
  const ast::TypeNode *baseType = constraint.getLHS();
  const ast::TypeNode *indexType = constraint.getRHS();

  if (baseType == nullptr) {
    return makeFailureResult("indexable constraint requires a base type");
  }

  if (indexType == nullptr) {
    return makeFailureResult("indexable constraint requires an index type");
  }

  const bool baseIndexable =
      TypeChecker_.isArrayType(baseType) ||
      TypeChecker_.isPointerType(baseType) ||
      TypeChecker_.isStringType(baseType);

  if (!baseIndexable) {
    return makeFailureResult("base type is not indexable");
  }

  if (!TypeChecker_.isIntegralType(indexType)) {
    return makeFailureResult("index expression must have integral type");
  }

  return makeSuccessResult("index operation is valid");
}

} // namespace sema
} // namespace veyra