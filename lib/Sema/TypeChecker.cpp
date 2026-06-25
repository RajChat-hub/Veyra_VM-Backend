//===--- TypeChecker.cpp - Veyra Semantic Type Checking -------------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Semantic type-checking implementation for the Veyra compiler toolchain.
//
//===----------------------------------------------------------------------===//

#include "veyra/Sema/TypeChecker.h"

#include "veyra/AST/Decl.h"
#include "veyra/AST/Expr.h"
#include "veyra/AST/Stmt.h"
#include "veyra/AST/Type.h"

#include <string>
#include <utility>

namespace veyra {
namespace sema {

namespace {

using namespace veyra::ast;

[[nodiscard]] basic::SourceRange makeBuiltinRange() noexcept {
  return basic::SourceRange();
}

[[nodiscard]] std::string typeToString(const TypeNode *type) {
  if (type == nullptr) {
    return "<null-type>";
  }

  switch (type->getKind()) {
  case ASTNodeKind::BuiltinType:
    return toString(static_cast<const BuiltinTypeNode *>(type)->getBuiltinKind());
  case ASTNodeKind::NamedType:
    return static_cast<const NamedTypeNode *>(type)->getName().str();
  case ASTNodeKind::PointerType: {
    const auto *ptr = static_cast<const PointerTypeNode *>(type);
    return "*" + typeToString(ptr->getPointeeType());
  }
  case ASTNodeKind::ArrayType: {
    const auto *arr = static_cast<const ArrayTypeNode *>(type);
    return "[" + std::to_string(arr->getElementCount()) + "]" +
           typeToString(arr->getElementType());
  }
  case ASTNodeKind::FunctionType:
    return "func(...)";
  default:
    return "<invalid-type>";
  }
}

} // namespace

const char *toString(TypeMatchKind kind) noexcept {
  switch (kind) {
  case TypeMatchKind::Invalid:
    return "Invalid";
  case TypeMatchKind::Exact:
    return "Exact";
  case TypeMatchKind::Compatible:
    return "Compatible";
  case TypeMatchKind::Incompatible:
    return "Incompatible";
  }
  return "Invalid";
}

TypeChecker::TypeChecker(Sema &sema,
                         basic::DiagnosticEngine &diagnostics,
                         SymbolTable &symbols) noexcept
    : Sema_(sema), Diagnostics_(diagnostics), Symbols_(symbols) {}

bool TypeChecker::checkModule(ast::Module &module) {
  bool ok = true;

  for (const auto &decl : module.getTopLevelDecls()) {
    if (decl && !checkDecl(*decl)) {
      ok = false;
    }
  }

  return ok;
}

bool TypeChecker::checkDecl(ast::Decl &decl) {
  switch (decl.getKind()) {
  case ast::ASTNodeKind::TypeAliasDecl:
    return checkTypeAliasDecl(static_cast<ast::TypeAliasDecl &>(decl));
  case ast::ASTNodeKind::ConstDecl:
    return checkConstDecl(static_cast<ast::ConstDecl &>(decl));
  case ast::ASTNodeKind::FuncDecl:
    return checkFuncDecl(static_cast<ast::FuncDecl &>(decl));
  case ast::ASTNodeKind::StructDecl:
    return checkStructDecl(static_cast<ast::StructDecl &>(decl));
  case ast::ASTNodeKind::EnumDecl:
    return checkEnumDecl(static_cast<ast::EnumDecl &>(decl));
  case ast::ASTNodeKind::FieldDecl:
    return checkFieldDecl(static_cast<ast::FieldDecl &>(decl));
  case ast::ASTNodeKind::ParamDecl:
    return checkParamDecl(static_cast<ast::ParamDecl &>(decl));
  case ast::ASTNodeKind::ModuleDecl:
  case ast::ASTNodeKind::ImportDecl:
    return true;
  default:
    diagnoseError(decl, "unsupported declaration kind in type checker");
    return false;
  }
}

bool TypeChecker::checkStmt(ast::Stmt &stmt) {
  switch (stmt.getKind()) {
  case ast::ASTNodeKind::BlockStmt:
    return checkBlockStmt(static_cast<ast::BlockStmt &>(stmt));
  case ast::ASTNodeKind::IfStmt:
    return checkIfStmt(static_cast<ast::IfStmt &>(stmt));
  case ast::ASTNodeKind::WhileStmt:
    return checkWhileStmt(static_cast<ast::WhileStmt &>(stmt));
  case ast::ASTNodeKind::ForStmt:
    return checkForStmt(static_cast<ast::ForStmt &>(stmt));
  case ast::ASTNodeKind::ReturnStmt:
    return checkReturnStmt(static_cast<ast::ReturnStmt &>(stmt));
  case ast::ASTNodeKind::BreakStmt:
    return checkBreakStmt(static_cast<ast::BreakStmt &>(stmt));
  case ast::ASTNodeKind::ContinueStmt:
    return checkContinueStmt(static_cast<ast::ContinueStmt &>(stmt));
  case ast::ASTNodeKind::ExprStmt:
    return checkExprStmt(static_cast<ast::ExprStmt &>(stmt));
  case ast::ASTNodeKind::LetStmt:
    return checkLetStmt(static_cast<ast::LetStmt &>(stmt));
  case ast::ASTNodeKind::VarStmt:
    return checkVarStmt(static_cast<ast::VarStmt &>(stmt));
  default:
    diagnoseError(stmt, "unsupported statement kind in type checker");
    return false;
  }
}

bool TypeChecker::checkExpr(ast::Expr &expr) {
  return checkExprAndGetType(expr) != nullptr;
}

bool TypeChecker::checkTypeNode(ast::TypeNode &typeNode) {
  switch (typeNode.getKind()) {
  case ast::ASTNodeKind::BuiltinType:
    return true;
  case ast::ASTNodeKind::NamedType:
    return resolveNamedType(static_cast<ast::NamedTypeNode *>(&typeNode)) != nullptr;
  case ast::ASTNodeKind::PointerType: {
    auto &ptr = static_cast<ast::PointerTypeNode &>(typeNode);
    return ptr.getPointeeType() != nullptr &&
           checkTypeNode(*ptr.getPointeeType());
  }
  case ast::ASTNodeKind::ArrayType: {
    auto &arr = static_cast<ast::ArrayTypeNode &>(typeNode);
    return arr.getElementType() != nullptr &&
           checkTypeNode(*arr.getElementType());
  }
  case ast::ASTNodeKind::FunctionType: {
    auto &fn = static_cast<ast::FunctionTypeNode &>(typeNode);
    bool ok = true;
    for (const auto &param : fn.getParamTypes()) {
      if (!param || !checkTypeNode(*param)) {
        ok = false;
      }
    }
    if (fn.hasReturnType() && !checkTypeNode(*fn.getReturnType())) {
      ok = false;
    }
    return ok;
  }
  default:
    diagnoseError(typeNode, "unsupported type node in type checker");
    return false;
  }
}

bool TypeChecker::checkTypeAliasDecl(ast::TypeAliasDecl &decl) {
  return decl.getAliasedType() != nullptr &&
         checkTypeNode(*decl.getAliasedType());
}

bool TypeChecker::checkConstDecl(ast::ConstDecl &decl) {
  if (decl.getType() == nullptr || decl.getInitializer() == nullptr) {
    diagnoseError(decl, "const declaration requires a type and initializer");
    return false;
  }

  if (!checkTypeNode(*decl.getType())) {
    return false;
  }

  ast::TypeNode *initType = checkExprAndGetType(*decl.getInitializer());
  if (initType == nullptr) {
    return false;
  }

  if (!isAssignable(decl.getType(), initType)) {
    diagnoseTypeMismatch(decl, decl.getType(), initType);
    return false;
  }

  return true;
}

bool TypeChecker::checkFuncDecl(ast::FuncDecl &decl) {
  bool ok = true;

  for (const auto &param : decl.getParams()) {
    if (!param || !checkParamDecl(*param)) {
      ok = false;
    }
  }

  if (decl.getReturnType() != nullptr && !checkTypeNode(*decl.getReturnType())) {
    ok = false;
  }

  ast::FuncDecl *saved = CurrentFunction_;
  CurrentFunction_ = &decl;

  if (!decl.isExtern()) {
    if (decl.getBody() == nullptr) {
      diagnoseError(decl, "non-extern function requires a body");
      ok = false;
    } else if (!checkStmt(*decl.getBody())) {
      ok = false;
    }
  }

  CurrentFunction_ = saved;
  return ok;
}

bool TypeChecker::checkStructDecl(ast::StructDecl &decl) {
  bool ok = true;
  for (const auto &field : decl.getFields()) {
    if (!field || !checkFieldDecl(*field)) {
      ok = false;
    }
  }
  return ok;
}

bool TypeChecker::checkEnumDecl(ast::EnumDecl &decl) {
  bool ok = true;

  for (auto &variant : decl.getVariants()) {
    for (auto &payloadType : variant.PayloadTypes) {
      if (!payloadType || !checkTypeNode(*payloadType)) {
        ok = false;
      }
    }
  }

  return ok;
}

bool TypeChecker::checkFieldDecl(ast::FieldDecl &decl) {
  if (decl.getType() == nullptr) {
    diagnoseError(decl, "field declaration requires a type");
    return false;
  }
  return checkTypeNode(*decl.getType());
}

bool TypeChecker::checkParamDecl(ast::ParamDecl &decl) {
  if (decl.getType() == nullptr) {
    diagnoseError(decl, "parameter declaration requires a type");
    return false;
  }
  return checkTypeNode(*decl.getType());
}

bool TypeChecker::checkBlockStmt(ast::BlockStmt &stmt) {
  bool ok = true;
  for (const auto &child : stmt.getStatements()) {
    if (child && !checkStmt(*child)) {
      ok = false;
    }
  }
  return ok;
}

bool TypeChecker::checkIfStmt(ast::IfStmt &stmt) {
  if (stmt.getCondition() == nullptr || stmt.getThenBranch() == nullptr) {
    diagnoseError(stmt, "if statement is incomplete");
    return false;
  }

  ast::TypeNode *condType = checkExprAndGetType(*stmt.getCondition());
  if (condType == nullptr) {
    return false;
  }

  bool ok = true;

  if (!isConditionType(condType)) {
    diagnoseInvalidOperandType(stmt, "if condition", condType);
    ok = false;
  }

  if (!checkStmt(*stmt.getThenBranch())) {
    ok = false;
  }

  if (stmt.hasElseBranch() && !checkStmt(*stmt.getElseBranch())) {
    ok = false;
  }

  return ok;
}

bool TypeChecker::checkWhileStmt(ast::WhileStmt &stmt) {
  if (stmt.getCondition() == nullptr || stmt.getBody() == nullptr) {
    diagnoseError(stmt, "while statement is incomplete");
    return false;
  }

  ast::TypeNode *condType = checkExprAndGetType(*stmt.getCondition());
  if (condType == nullptr) {
    return false;
  }

  bool ok = true;

  if (!isConditionType(condType)) {
    diagnoseInvalidOperandType(stmt, "while condition", condType);
    ok = false;
  }

  if (!checkStmt(*stmt.getBody())) {
    ok = false;
  }

  return ok;
}

bool TypeChecker::checkForStmt(ast::ForStmt &stmt) {
  if (stmt.getIterableExpr() == nullptr || stmt.getBody() == nullptr) {
    diagnoseError(stmt, "for statement is incomplete");
    return false;
  }

  ast::TypeNode *iterType = checkExprAndGetType(*stmt.getIterableExpr());
  if (iterType == nullptr) {
    return false;
  }

  bool ok = true;

  if (!isArrayType(iterType) && !isStringType(iterType)) {
    diagnoseInvalidOperandType(stmt, "for iterable", iterType);
    ok = false;
  }

  if (!checkStmt(*stmt.getBody())) {
    ok = false;
  }

  return ok;
}

bool TypeChecker::checkReturnStmt(ast::ReturnStmt &stmt) {
  if (!isInsideFunction()) {
    diagnoseError(stmt, "return statement outside of function");
    return false;
  }

  ast::TypeNode *returnType = getCurrentFunctionReturnType();
  if (returnType == nullptr) {
    returnType = getVoidType();
  }

  if (!stmt.hasValue()) {
    if (!isVoidType(returnType)) {
      diagnoseTypeMismatch(stmt, returnType, getVoidType());
      return false;
    }
    return true;
  }

  ast::TypeNode *valueType = checkExprAndGetType(*stmt.getValue());
  if (valueType == nullptr) {
    return false;
  }

  if (!isAssignable(returnType, valueType)) {
    diagnoseTypeMismatch(stmt, returnType, valueType);
    return false;
  }

  return true;
}

bool TypeChecker::checkBreakStmt(ast::BreakStmt &stmt) {
  (void)stmt;
  return true;
}

bool TypeChecker::checkContinueStmt(ast::ContinueStmt &stmt) {
  (void)stmt;
  return true;
}

bool TypeChecker::checkExprStmt(ast::ExprStmt &stmt) {
  return stmt.getExpr() != nullptr &&
         checkExpr(*stmt.getExpr());
}

bool TypeChecker::checkLetStmt(ast::LetStmt &stmt) {
  if (!stmt.hasInitializer()) {
    diagnoseError(stmt, "let statement requires an initializer");
    return false;
  }

  ast::TypeNode *initType = checkExprAndGetType(*stmt.getInitializer());
  if (initType == nullptr) {
    return false;
  }

  if (stmt.hasType()) {
    if (!checkTypeNode(*stmt.getType())) {
      return false;
    }
    if (!isAssignable(stmt.getType(), initType)) {
      diagnoseTypeMismatch(stmt, stmt.getType(), initType);
      return false;
    }
  }

  return true;
}

bool TypeChecker::checkVarStmt(ast::VarStmt &stmt) {
  if (!stmt.hasType() && !stmt.hasInitializer()) {
    diagnoseError(stmt, "var statement requires a type or initializer");
    return false;
  }

  bool ok = true;
  ast::TypeNode *initType = nullptr;

  if (stmt.hasInitializer()) {
    initType = checkExprAndGetType(*stmt.getInitializer());
    if (initType == nullptr) {
      ok = false;
    }
  }

  if (stmt.hasType()) {
    if (!checkTypeNode(*stmt.getType())) {
      ok = false;
    } else if (initType != nullptr && !isAssignable(stmt.getType(), initType)) {
      diagnoseTypeMismatch(stmt, stmt.getType(), initType);
      ok = false;
    }
  }

  return ok;
}

ast::TypeNode *TypeChecker::checkExprAndGetType(ast::Expr &expr) {
  if (ast::TypeNode *cached = getInferredType(&expr)) {
    return cached;
  }

  ast::TypeNode *result = checkExprImpl(expr);
  if (result != nullptr) {
    setInferredType(&expr, result);
  }
  return result;
}

ast::TypeNode *TypeChecker::checkNameExpr(ast::NameExpr &expr) {
  Symbol *symbol = Symbols_.findVisible(expr.getName());
  if (symbol == nullptr) {
    diagnoseUnknownName(expr, expr.getName());
    return nullptr;
  }

  if (symbol->hasType()) {
    return const_cast<ast::TypeNode *>(symbol->getType());
  }

  if (const ast::Decl *decl = symbol->getDecl()) {
    switch (decl->getKind()) {
    case ast::ASTNodeKind::ConstDecl:
      return const_cast<ast::TypeNode *>(static_cast<const ast::ConstDecl *>(decl)->getType());
    case ast::ASTNodeKind::FieldDecl:
      return const_cast<ast::TypeNode *>(static_cast<const ast::FieldDecl *>(decl)->getType());
    case ast::ASTNodeKind::ParamDecl:
      return const_cast<ast::TypeNode *>(static_cast<const ast::ParamDecl *>(decl)->getType());
    case ast::ASTNodeKind::FuncDecl: {
      auto *fnType = new ast::FunctionTypeNode(makeBuiltinRange());
      const auto *funcDecl = static_cast<const ast::FuncDecl *>(decl);
      for (const auto &param : funcDecl->getParams()) {
        if (param && param->getType()) {
          fnType->addParamType(std::unique_ptr<ast::TypeNode>());
        }
      }
      if (funcDecl->getReturnType()) {
        fnType->setReturnType(std::unique_ptr<ast::TypeNode>());
      }
      return fnType;
    }
    default:
      break;
    }
  }

  diagnoseUnknownName(expr, expr.getName());
  return nullptr;
}

ast::TypeNode *TypeChecker::checkLiteralExpr(ast::LiteralExpr &expr) {
  switch (expr.getLiteralKind()) {
  case ast::LiteralKind::Integer:
    return getI32Type();
  case ast::LiteralKind::Float:
    return getF64Type();
  case ast::LiteralKind::Boolean:
    return getBoolType();
  case ast::LiteralKind::String:
    return getStrType();
  default:
    diagnoseError(expr, "invalid literal kind");
    return nullptr;
  }
}

ast::TypeNode *TypeChecker::checkUnaryExpr(ast::UnaryExpr &expr) {
  if (expr.getOperand() == nullptr) {
    diagnoseError(expr, "unary expression missing operand");
    return nullptr;
  }

  ast::TypeNode *operandType = checkExprAndGetType(*expr.getOperand());
  if (operandType == nullptr) {
    return nullptr;
  }

  switch (expr.getOperatorKind()) {
  case ast::UnaryOperatorKind::Plus:
  case ast::UnaryOperatorKind::Minus:
    if (!isNumericType(operandType)) {
      diagnoseInvalidOperandType(expr, "unary numeric operator", operandType);
      return nullptr;
    }
    return operandType;

  case ast::UnaryOperatorKind::LogicalNot:
    if (!isConditionType(operandType)) {
      diagnoseInvalidOperandType(expr, "logical not", operandType);
      return nullptr;
    }
    return getBoolType();

  case ast::UnaryOperatorKind::AddressOf:
    return new ast::PointerTypeNode(expr.getSourceRange(),
                                    std::unique_ptr<ast::TypeNode>());

  case ast::UnaryOperatorKind::Dereference:
    if (!isPointerType(operandType)) {
      diagnoseInvalidOperandType(expr, "dereference", operandType);
      return nullptr;
    }
    return static_cast<ast::PointerTypeNode *>(operandType)->getPointeeType();

  default:
    diagnoseError(expr, "invalid unary operator");
    return nullptr;
  }
}

ast::TypeNode *TypeChecker::checkBinaryExpr(ast::BinaryExpr &expr) {
  if (expr.getLHS() == nullptr || expr.getRHS() == nullptr) {
    diagnoseError(expr, "binary expression missing operands");
    return nullptr;
  }

  ast::TypeNode *lhsType = checkExprAndGetType(*expr.getLHS());
  ast::TypeNode *rhsType = checkExprAndGetType(*expr.getRHS());
  if (lhsType == nullptr || rhsType == nullptr) {
    return nullptr;
  }

  switch (expr.getOperatorKind()) {
  case ast::BinaryOperatorKind::Add:
  case ast::BinaryOperatorKind::Sub:
  case ast::BinaryOperatorKind::Mul:
  case ast::BinaryOperatorKind::Div:
  case ast::BinaryOperatorKind::Mod:
    if (!isNumericType(lhsType) || !isNumericType(rhsType)) {
      diagnoseInvalidBinaryOperandTypes(expr, "numeric operator", lhsType, rhsType);
      return nullptr;
    }
    if (!areTypesCompatible(lhsType, rhsType)) {
      diagnoseTypeMismatch(expr, lhsType, rhsType);
      return nullptr;
    }
    return lhsType;

  case ast::BinaryOperatorKind::Equal:
  case ast::BinaryOperatorKind::NotEqual:
    if (!areTypesCompatible(lhsType, rhsType)) {
      diagnoseTypeMismatch(expr, lhsType, rhsType);
      return nullptr;
    }
    return getBoolType();

  case ast::BinaryOperatorKind::Less:
  case ast::BinaryOperatorKind::LessEqual:
  case ast::BinaryOperatorKind::Greater:
  case ast::BinaryOperatorKind::GreaterEqual:
    if (!isNumericType(lhsType) || !isNumericType(rhsType)) {
      diagnoseInvalidBinaryOperandTypes(expr, "comparison operator", lhsType, rhsType);
      return nullptr;
    }
    if (!areTypesCompatible(lhsType, rhsType)) {
      diagnoseTypeMismatch(expr, lhsType, rhsType);
      return nullptr;
    }
    return getBoolType();

  case ast::BinaryOperatorKind::LogicalAnd:
  case ast::BinaryOperatorKind::LogicalOr:
    if (!isConditionType(lhsType) || !isConditionType(rhsType)) {
      diagnoseInvalidBinaryOperandTypes(expr, "logical operator", lhsType, rhsType);
      return nullptr;
    }
    return getBoolType();

  default:
    diagnoseError(expr, "invalid binary operator");
    return nullptr;
  }
}

ast::TypeNode *TypeChecker::checkAssignExpr(ast::AssignExpr &expr) {
  if (expr.getLHS() == nullptr || expr.getRHS() == nullptr) {
    diagnoseError(expr, "assignment expression missing operands");
    return nullptr;
  }

  ast::TypeNode *lhsType = checkExprAndGetType(*expr.getLHS());
  ast::TypeNode *rhsType = checkExprAndGetType(*expr.getRHS());
  if (lhsType == nullptr || rhsType == nullptr) {
    return nullptr;
  }

  if (!isAssignable(lhsType, rhsType)) {
    diagnoseTypeMismatch(expr, lhsType, rhsType);
    return nullptr;
  }

  return lhsType;
}

ast::TypeNode *TypeChecker::checkCallExpr(ast::CallExpr &expr) {
  if (expr.getCallee() == nullptr) {
    diagnoseError(expr, "call expression missing callee");
    return nullptr;
  }

  ast::TypeNode *calleeType = checkExprAndGetType(*expr.getCallee());
  if (calleeType == nullptr) {
    return nullptr;
  }

  const auto *functionType = dynamic_cast<const ast::FunctionTypeNode *>(calleeType);
  if (functionType == nullptr && !isFunctionType(calleeType)) {
    diagnoseInvalidOperandType(expr, "call", calleeType);
    return nullptr;
  }

  if (functionType != nullptr && !checkCallArgumentTypes(expr, functionType)) {
    return nullptr;
  }

  if (functionType != nullptr && functionType->hasReturnType()) {
    return const_cast<ast::TypeNode *>(functionType->getReturnType());
  }

  return getVoidType();
}

ast::TypeNode *TypeChecker::checkMemberExpr(ast::MemberExpr &expr) {
  if (expr.getBase() == nullptr) {
    diagnoseError(expr, "member expression missing base");
    return nullptr;
  }

  ast::TypeNode *baseType = checkExprAndGetType(*expr.getBase());
  if (baseType == nullptr) {
    return nullptr;
  }

  const ast::NamedTypeNode *named = dynamic_cast<const ast::NamedTypeNode *>(baseType);
  if (named == nullptr) {
    diagnoseInvalidOperandType(expr, "member access", baseType);
    return nullptr;
  }

  Symbol *symbol = Symbols_.findVisible(named->getName());
  if (symbol == nullptr || symbol->getDecl() == nullptr ||
      symbol->getDecl()->getKind() != ast::ASTNodeKind::StructDecl) {
    diagnoseUnknownType(expr, named->getName());
    return nullptr;
  }

  auto *structDecl = static_cast<ast::StructDecl *>(symbol->getDecl());
  for (const auto &field : structDecl->getFields()) {
    if (field && field->getName() == expr.getMemberName()) {
      return field->getType();
    }
  }

  diagnoseError(expr, "unknown struct member");
  return nullptr;
}

ast::TypeNode *TypeChecker::checkIndexExpr(ast::IndexExpr &expr) {
  if (expr.getBase() == nullptr || expr.getIndex() == nullptr) {
    diagnoseError(expr, "index expression is incomplete");
    return nullptr;
  }

  ast::TypeNode *baseType = checkExprAndGetType(*expr.getBase());
  ast::TypeNode *indexType = checkExprAndGetType(*expr.getIndex());
  if (baseType == nullptr || indexType == nullptr) {
    return nullptr;
  }

  if (!isIntegralType(indexType)) {
    diagnoseInvalidOperandType(expr, "index expression", indexType);
    return nullptr;
  }

  if (isArrayType(baseType)) {
    return static_cast<ast::ArrayTypeNode *>(baseType)->getElementType();
  }

  if (isStringType(baseType)) {
    return getStrType();
  }

  diagnoseInvalidOperandType(expr, "indexed base", baseType);
  return nullptr;
}

ast::TypeNode *TypeChecker::checkCastExpr(ast::CastExpr &expr) {
  if (expr.getValue() == nullptr || expr.getTargetType() == nullptr) {
    diagnoseError(expr, "cast expression is incomplete");
    return nullptr;
  }

  ast::TypeNode *valueType = checkExprAndGetType(*expr.getValue());
  if (valueType == nullptr || !checkTypeNode(*expr.getTargetType())) {
    return nullptr;
  }

  if (!isCastAllowed(valueType, expr.getTargetType())) {
    diagnoseTypeMismatch(expr, expr.getTargetType(), valueType);
    return nullptr;
  }

  return expr.getTargetType();
}

ast::TypeNode *TypeChecker::checkStructInitExpr(ast::StructInitExpr &expr) {
  Symbol *symbol = Symbols_.findVisible(expr.getTypeName());
  if (symbol == nullptr || symbol->getDecl() == nullptr ||
      symbol->getDecl()->getKind() != ast::ASTNodeKind::StructDecl) {
    diagnoseUnknownType(expr, expr.getTypeName());
    return nullptr;
  }

  auto *structDecl = static_cast<ast::StructDecl *>(symbol->getDecl());
  if (!checkStructInitFields(expr, structDecl)) {
    return nullptr;
  }

  return new ast::NamedTypeNode(expr.getSourceRange(), expr.getTypeName());
}

ast::TypeNode *TypeChecker::checkArrayExpr(ast::ArrayExpr &expr) {
  if (expr.getElements().empty()) {
    diagnoseError(expr, "cannot infer type of empty array literal");
    return nullptr;
  }

  ast::TypeNode *elementType = nullptr;

  for (const auto &element : expr.getElements()) {
    if (!element) {
      diagnoseError(expr, "array element is null");
      return nullptr;
    }

    ast::TypeNode *current = checkExprAndGetType(*element);
    if (current == nullptr) {
      return nullptr;
    }

    if (elementType == nullptr) {
      elementType = current;
    } else if (!areTypesCompatible(elementType, current)) {
      diagnoseTypeMismatch(expr, elementType, current);
      return nullptr;
    }
  }

  return new ast::ArrayTypeNode(
      expr.getSourceRange(),
      static_cast<std::uint64_t>(expr.getElements().size()),
      std::unique_ptr<ast::TypeNode>());
}

ast::TypeNode *TypeChecker::checkSizeofExpr(ast::SizeofExpr &expr) {
  if (expr.getQueriedType() == nullptr) {
    diagnoseError(expr, "sizeof expression requires a type");
    return nullptr;
  }

  if (!checkTypeNode(*expr.getQueriedType())) {
    return nullptr;
  }

  return getU64Type();
}

TypeMatchKind TypeChecker::compareTypes(const ast::TypeNode *lhs,
                                        const ast::TypeNode *rhs) const noexcept {
  if (lhs == nullptr || rhs == nullptr) {
    return TypeMatchKind::Invalid;
  }

  if (areTypesExactlyEqual(lhs, rhs)) {
    return TypeMatchKind::Exact;
  }

  if (areTypesCompatible(lhs, rhs)) {
    return TypeMatchKind::Compatible;
  }

  return TypeMatchKind::Incompatible;
}

bool TypeChecker::areTypesExactlyEqual(const ast::TypeNode *lhs,
                                       const ast::TypeNode *rhs) const noexcept {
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
  case ast::ASTNodeKind::BuiltinType:
    return static_cast<const ast::BuiltinTypeNode *>(lhs)->getBuiltinKind() ==
           static_cast<const ast::BuiltinTypeNode *>(rhs)->getBuiltinKind();

  case ast::ASTNodeKind::NamedType:
    return static_cast<const ast::NamedTypeNode *>(lhs)->getName() ==
           static_cast<const ast::NamedTypeNode *>(rhs)->getName();

  case ast::ASTNodeKind::PointerType:
    return areTypesExactlyEqual(
        static_cast<const ast::PointerTypeNode *>(lhs)->getPointeeType(),
        static_cast<const ast::PointerTypeNode *>(rhs)->getPointeeType());

  case ast::ASTNodeKind::ArrayType: {
    const auto *l = static_cast<const ast::ArrayTypeNode *>(lhs);
    const auto *r = static_cast<const ast::ArrayTypeNode *>(rhs);
    return l->getElementCount() == r->getElementCount() &&
           areTypesExactlyEqual(l->getElementType(), r->getElementType());
  }

  case ast::ASTNodeKind::FunctionType: {
    const auto *l = static_cast<const ast::FunctionTypeNode *>(lhs);
    const auto *r = static_cast<const ast::FunctionTypeNode *>(rhs);

    if (l->getParamTypes().size() != r->getParamTypes().size()) {
      return false;
    }

    for (std::size_t i = 0; i < l->getParamTypes().size(); ++i) {
      if (!areTypesExactlyEqual(l->getParamTypes()[i].get(),
                                r->getParamTypes()[i].get())) {
        return false;
      }
    }

    return areTypesExactlyEqual(l->getReturnType(), r->getReturnType());
  }

  default:
    return false;
  }
}

bool TypeChecker::areTypesCompatible(const ast::TypeNode *lhs,
                                     const ast::TypeNode *rhs) const noexcept {
  if (areTypesExactlyEqual(lhs, rhs)) {
    return true;
  }

  if (lhs == nullptr || rhs == nullptr) {
    return false;
  }

  if (isNumericType(lhs) && isNumericType(rhs)) {
    return true;
  }

  return false;
}

bool TypeChecker::isAssignable(const ast::TypeNode *targetType,
                               const ast::TypeNode *valueType) const noexcept {
  return compareTypes(targetType, valueType) != TypeMatchKind::Incompatible;
}

bool TypeChecker::isCastAllowed(const ast::TypeNode *sourceType,
                                const ast::TypeNode *targetType) const noexcept {
  if (sourceType == nullptr || targetType == nullptr) {
    return false;
  }

  if (areTypesCompatible(sourceType, targetType)) {
    return true;
  }

  if (isPointerType(sourceType) && isPointerType(targetType)) {
    return true;
  }

  return false;
}

bool TypeChecker::isConditionType(const ast::TypeNode *type) const noexcept {
  return isBooleanType(type);
}

bool TypeChecker::isNumericType(const ast::TypeNode *type) const noexcept {
  return isIntegralType(type) || isFloatingType(type);
}

bool TypeChecker::isIntegralType(const ast::TypeNode *type) const noexcept {
  switch (getBuiltinKind(type)) {
  case ast::BuiltinTypeKind::I8:
  case ast::BuiltinTypeKind::I16:
  case ast::BuiltinTypeKind::I32:
  case ast::BuiltinTypeKind::I64:
  case ast::BuiltinTypeKind::U8:
  case ast::BuiltinTypeKind::U16:
  case ast::BuiltinTypeKind::U32:
  case ast::BuiltinTypeKind::U64:
    return true;
  default:
    return false;
  }
}

bool TypeChecker::isFloatingType(const ast::TypeNode *type) const noexcept {
  switch (getBuiltinKind(type)) {
  case ast::BuiltinTypeKind::F32:
  case ast::BuiltinTypeKind::F64:
    return true;
  default:
    return false;
  }
}

bool TypeChecker::isBooleanType(const ast::TypeNode *type) const noexcept {
  return getBuiltinKind(type) == ast::BuiltinTypeKind::Bool;
}

bool TypeChecker::isVoidType(const ast::TypeNode *type) const noexcept {
  return getBuiltinKind(type) == ast::BuiltinTypeKind::Void;
}

bool TypeChecker::isStringType(const ast::TypeNode *type) const noexcept {
  return getBuiltinKind(type) == ast::BuiltinTypeKind::Str;
}

bool TypeChecker::isPointerType(const ast::TypeNode *type) const noexcept {
  return type != nullptr && type->getKind() == ast::ASTNodeKind::PointerType;
}

bool TypeChecker::isArrayType(const ast::TypeNode *type) const noexcept {
  return type != nullptr && type->getKind() == ast::ASTNodeKind::ArrayType;
}

bool TypeChecker::isFunctionType(const ast::TypeNode *type) const noexcept {
  return type != nullptr && type->getKind() == ast::ASTNodeKind::FunctionType;
}

ast::TypeNode *TypeChecker::getBuiltinType(ast::BuiltinTypeKind kind) {
  const std::uint8_t key = static_cast<std::uint8_t>(kind);
  auto it = BuiltinTypeCache_.find(key);
  if (it != BuiltinTypeCache_.end()) {
    return it->second;
  }

  auto *type = new ast::BuiltinTypeNode(makeBuiltinRange(), kind);
  BuiltinTypeCache_.emplace(key, type);
  return type;
}

const ast::TypeNode *TypeChecker::getBuiltinType(ast::BuiltinTypeKind kind) const {
  const std::uint8_t key = static_cast<std::uint8_t>(kind);
  auto it = BuiltinTypeCache_.find(key);
  if (it != BuiltinTypeCache_.end()) {
    return it->second;
  }
  return nullptr;
}

ast::TypeNode *TypeChecker::getBoolType() {
  return getBuiltinType(ast::BuiltinTypeKind::Bool);
}

ast::TypeNode *TypeChecker::getVoidType() {
  return getBuiltinType(ast::BuiltinTypeKind::Void);
}

ast::TypeNode *TypeChecker::getI32Type() {
  return getBuiltinType(ast::BuiltinTypeKind::I32);
}

ast::TypeNode *TypeChecker::getU64Type() {
  return getBuiltinType(ast::BuiltinTypeKind::U64);
}

ast::TypeNode *TypeChecker::getF64Type() {
  return getBuiltinType(ast::BuiltinTypeKind::F64);
}

ast::TypeNode *TypeChecker::getStrType() {
  return getBuiltinType(ast::BuiltinTypeKind::Str);
}

ast::TypeNode *TypeChecker::getCurrentFunctionReturnType() noexcept {
  if (CurrentFunction_ == nullptr) {
    return nullptr;
  }
  return CurrentFunction_->getReturnType();
}

const ast::TypeNode *TypeChecker::getCurrentFunctionReturnType() const noexcept {
  if (CurrentFunction_ == nullptr) {
    return nullptr;
  }
  return CurrentFunction_->getReturnType();
}

void TypeChecker::setInferredType(const ast::Expr *expr,
                                  ast::TypeNode *type) noexcept {
  if (expr != nullptr) {
    InferredExprTypes_[expr] = type;
  }
}

ast::TypeNode *TypeChecker::getInferredType(const ast::Expr *expr) noexcept {
  auto it = InferredExprTypes_.find(expr);
  if (it == InferredExprTypes_.end()) {
    return nullptr;
  }
  return it->second;
}

const ast::TypeNode *TypeChecker::getInferredType(const ast::Expr *expr) const noexcept {
  auto it = InferredExprTypes_.find(expr);
  if (it == InferredExprTypes_.end()) {
    return nullptr;
  }
  return it->second;
}

void TypeChecker::clearInferredTypes() noexcept {
  InferredExprTypes_.clear();
}

void TypeChecker::diagnoseTypeMismatch(const ast::ASTNode &node,
                                       const ast::TypeNode *expectedType,
                                       const ast::TypeNode *actualType) {
  const std::string message =
      "type mismatch: expected '" + typeToString(expectedType) +
      "', got '" + typeToString(actualType) + "'";
  diagnoseError(node, message.c_str());
}

void TypeChecker::diagnoseInvalidOperandType(const ast::ASTNode &node,
                                             basic::StringRef operationName,
                                             const ast::TypeNode *operandType) {
  const std::string message =
      "invalid operand type for " + operationName.str() + ": '" +
      typeToString(operandType) + "'";
  diagnoseError(node, message.c_str());
}

void TypeChecker::diagnoseInvalidBinaryOperandTypes(const ast::ASTNode &node,
                                                    basic::StringRef operationName,
                                                    const ast::TypeNode *lhsType,
                                                    const ast::TypeNode *rhsType) {
  const std::string message =
      "invalid operand types for " + operationName.str() + ": '" +
      typeToString(lhsType) + "' and '" + typeToString(rhsType) + "'";
  diagnoseError(node, message.c_str());
}

void TypeChecker::diagnoseUnknownType(const ast::ASTNode &node,
                                      basic::StringRef typeName) {
  const std::string message = "unknown type: '" + typeName.str() + "'";
  diagnoseError(node, message.c_str());
}

void TypeChecker::diagnoseUnknownName(const ast::ASTNode &node,
                                      basic::StringRef name) {
  const std::string message = "unknown name: '" + name.str() + "'";
  diagnoseError(node, message.c_str());
}

void TypeChecker::diagnoseError(const ast::ASTNode &node,
                                const char *message) {
  (void)node;
  (void)message;
  // Hook into DiagnosticEngine once final diagnostic IDs / builder APIs are fixed.
}

ast::TypeNode *TypeChecker::checkExprImpl(ast::Expr &expr) {
  switch (expr.getKind()) {
  case ast::ASTNodeKind::NameExpr:
    return checkNameExpr(static_cast<ast::NameExpr &>(expr));
  case ast::ASTNodeKind::LiteralExpr:
    return checkLiteralExpr(static_cast<ast::LiteralExpr &>(expr));
  case ast::ASTNodeKind::UnaryExpr:
    return checkUnaryExpr(static_cast<ast::UnaryExpr &>(expr));
  case ast::ASTNodeKind::BinaryExpr:
    return checkBinaryExpr(static_cast<ast::BinaryExpr &>(expr));
  case ast::ASTNodeKind::AssignExpr:
    return checkAssignExpr(static_cast<ast::AssignExpr &>(expr));
  case ast::ASTNodeKind::CallExpr:
    return checkCallExpr(static_cast<ast::CallExpr &>(expr));
  case ast::ASTNodeKind::MemberExpr:
    return checkMemberExpr(static_cast<ast::MemberExpr &>(expr));
  case ast::ASTNodeKind::IndexExpr:
    return checkIndexExpr(static_cast<ast::IndexExpr &>(expr));
  case ast::ASTNodeKind::CastExpr:
    return checkCastExpr(static_cast<ast::CastExpr &>(expr));
  case ast::ASTNodeKind::StructInitExpr:
    return checkStructInitExpr(static_cast<ast::StructInitExpr &>(expr));
  case ast::ASTNodeKind::ArrayExpr:
    return checkArrayExpr(static_cast<ast::ArrayExpr &>(expr));
  case ast::ASTNodeKind::SizeofExpr:
    return checkSizeofExpr(static_cast<ast::SizeofExpr &>(expr));
  default:
    diagnoseError(expr, "unsupported expression kind in type checker");
    return nullptr;
  }
}

ast::TypeNode *TypeChecker::resolveNamedType(const ast::NamedTypeNode *type) const noexcept {
  if (type == nullptr) {
    return nullptr;
  }

  if (ast::BuiltinTypeKind builtin = ast::builtinTypeFromKeyword(type->getName());
      builtin != ast::BuiltinTypeKind::Invalid) {
    auto *self = const_cast<TypeChecker *>(this);
    return self->getBuiltinType(builtin);
  }

  if (const Symbol *symbol = Symbols_.findVisible(type->getName())) {
    if (symbol->isTypeSymbol()) {
      if (symbol->hasType()) {
        return const_cast<ast::TypeNode *>(symbol->getType());
      }

      if (const ast::Decl *decl = symbol->getDecl()) {
        switch (decl->getKind()) {
        case ast::ASTNodeKind::TypeAliasDecl:
          return const_cast<ast::TypeNode *>(static_cast<const ast::TypeAliasDecl *>(decl)->getAliasedType());
        case ast::ASTNodeKind::StructDecl:
        case ast::ASTNodeKind::EnumDecl:
          return const_cast<ast::NamedTypeNode *>(type);
        default:
          break;
        }
      }
    }
  }

  return nullptr;
}

bool TypeChecker::checkTypeIsComplete(const ast::TypeNode *type) const noexcept {
  if (type == nullptr) {
    return false;
  }

  if (type->getKind() == ast::ASTNodeKind::NamedType) {
    return resolveNamedType(static_cast<const ast::NamedTypeNode *>(type)) != nullptr;
  }

  return true;
}

bool TypeChecker::checkCallArgumentTypes(const ast::CallExpr &expr,
                                         const ast::FunctionTypeNode *functionType) {
  if (functionType == nullptr) {
    return false;
  }

  if (expr.getArguments().size() != functionType->getParamTypes().size()) {
    diagnoseError(expr, "argument count mismatch in call");
    return false;
  }

  for (std::size_t i = 0; i < expr.getArguments().size(); ++i) {
    const auto &arg = expr.getArguments()[i];
    const auto &paramType = functionType->getParamTypes()[i];

    if (!arg || !paramType) {
      diagnoseError(expr, "invalid call argument or parameter type");
      return false;
    }

    ast::TypeNode *argType = checkExprAndGetType(*arg);
    if (argType == nullptr) {
      return false;
    }

    if (!isAssignable(paramType.get(), argType)) {
      diagnoseTypeMismatch(expr, paramType.get(), argType);
      return false;
    }
  }

  return true;
}

bool TypeChecker::checkStructInitFields(const ast::StructInitExpr &expr,
                                        const ast::StructDecl *structDecl) {
  if (structDecl == nullptr) {
    return false;
  }

  for (const auto &fieldInit : expr.getFieldInits()) {
    const ast::FieldDecl *matched = nullptr;

    for (const auto &field : structDecl->getFields()) {
      if (field && field->getName() == basic::StringRef(fieldInit.Name)) {
        matched = field.get();
        break;
      }
    }

    if (matched == nullptr) {
      diagnoseError(expr, "unknown field in struct initializer");
      return false;
    }

    if (!fieldInit.Value) {
      diagnoseError(expr, "null field initializer expression");
      return false;
    }

    ast::TypeNode *valueType = checkExprAndGetType(*fieldInit.Value);
    if (valueType == nullptr) {
      return false;
    }

    if (!isAssignable(matched->getType(), valueType)) {
      diagnoseTypeMismatch(expr, matched->getType(), valueType);
      return false;
    }
  }

  return true;
}

ast::BuiltinTypeKind TypeChecker::getBuiltinKind(const ast::TypeNode *type) const noexcept {
  if (type == nullptr) {
    return ast::BuiltinTypeKind::Invalid;
  }

  if (type->getKind() == ast::ASTNodeKind::BuiltinType) {
    return static_cast<const ast::BuiltinTypeNode *>(type)->getBuiltinKind();
  }

  if (type->getKind() == ast::ASTNodeKind::NamedType) {
    const auto *resolved = resolveNamedType(static_cast<const ast::NamedTypeNode *>(type));
    if (resolved != nullptr && resolved != type) {
      return getBuiltinKind(resolved);
    }
  }

  return ast::BuiltinTypeKind::Invalid;
}

} // namespace sema
} // namespace veyra