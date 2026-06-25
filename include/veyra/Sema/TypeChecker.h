//===--- TypeChecker.h - Veyra Semantic Type Checking ---------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public semantic type-checking declarations for the Veyra compiler toolchain.
// This subsystem defines the stable type-checking interface used to validate
// declarations, statements, expressions, assignments, returns, calls, casts,
// and structural type rules for the Veyra language.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_SEMA_TYPECHECKER_H
#define VEYRA_SEMA_TYPECHECKER_H

#include "veyra/AST/Decl.h"
#include "veyra/AST/Expr.h"
#include "veyra/AST/Module.h"
#include "veyra/AST/Stmt.h"
#include "veyra/AST/Type.h"
#include "veyra/Basic/Diagnostics.h"
#include "veyra/Basic/StringRef.h"
#include "veyra/Sema/SymbolTable.h"

#include <cstddef>
#include <cstdint>
#include <unordered_map>

namespace veyra {
namespace sema {

class Sema;

enum class TypeMatchKind : std::uint8_t {
  Invalid = 0,
  Exact,
  Compatible,
  Incompatible
};

[[nodiscard]] const char *toString(TypeMatchKind kind) noexcept;

class TypeChecker final {
public:
  TypeChecker(Sema &sema,
              basic::DiagnosticEngine &diagnostics,
              SymbolTable &symbols) noexcept;

  TypeChecker(const TypeChecker &) = delete;
  TypeChecker &operator=(const TypeChecker &) = delete;

  TypeChecker(TypeChecker &&) = delete;
  TypeChecker &operator=(TypeChecker &&) = delete;

  ~TypeChecker() = default;

  [[nodiscard]] Sema &getSema() noexcept {
    return Sema_;
  }

  [[nodiscard]] const Sema &getSema() const noexcept {
    return Sema_;
  }

  [[nodiscard]] basic::DiagnosticEngine &getDiagnostics() noexcept {
    return Diagnostics_;
  }

  [[nodiscard]] const basic::DiagnosticEngine &getDiagnostics() const noexcept {
    return Diagnostics_;
  }

  [[nodiscard]] SymbolTable &getSymbolTable() noexcept {
    return Symbols_;
  }

  [[nodiscard]] const SymbolTable &getSymbolTable() const noexcept {
    return Symbols_;
  }

  //===--------------------------------------------------------------------===//
  // Whole-entity checking
  //===--------------------------------------------------------------------===//

  [[nodiscard]] bool checkModule(ast::Module &module);
  [[nodiscard]] bool checkDecl(ast::Decl &decl);
  [[nodiscard]] bool checkStmt(ast::Stmt &stmt);
  [[nodiscard]] bool checkExpr(ast::Expr &expr);
  [[nodiscard]] bool checkTypeNode(ast::TypeNode &typeNode);

  //===--------------------------------------------------------------------===//
  // Declaration checking
  //===--------------------------------------------------------------------===//

  [[nodiscard]] bool checkTypeAliasDecl(ast::TypeAliasDecl &decl);
  [[nodiscard]] bool checkConstDecl(ast::ConstDecl &decl);
  [[nodiscard]] bool checkFuncDecl(ast::FuncDecl &decl);
  [[nodiscard]] bool checkStructDecl(ast::StructDecl &decl);
  [[nodiscard]] bool checkEnumDecl(ast::EnumDecl &decl);
  [[nodiscard]] bool checkFieldDecl(ast::FieldDecl &decl);
  [[nodiscard]] bool checkParamDecl(ast::ParamDecl &decl);

  //===--------------------------------------------------------------------===//
  // Statement checking
  //===--------------------------------------------------------------------===//

  [[nodiscard]] bool checkBlockStmt(ast::BlockStmt &stmt);
  [[nodiscard]] bool checkIfStmt(ast::IfStmt &stmt);
  [[nodiscard]] bool checkWhileStmt(ast::WhileStmt &stmt);
  [[nodiscard]] bool checkForStmt(ast::ForStmt &stmt);
  [[nodiscard]] bool checkReturnStmt(ast::ReturnStmt &stmt);
  [[nodiscard]] bool checkBreakStmt(ast::BreakStmt &stmt);
  [[nodiscard]] bool checkContinueStmt(ast::ContinueStmt &stmt);
  [[nodiscard]] bool checkExprStmt(ast::ExprStmt &stmt);
  [[nodiscard]] bool checkLetStmt(ast::LetStmt &stmt);
  [[nodiscard]] bool checkVarStmt(ast::VarStmt &stmt);

  //===--------------------------------------------------------------------===//
  // Expression checking
  //===--------------------------------------------------------------------===//

  [[nodiscard]] ast::TypeNode *checkExprAndGetType(ast::Expr &expr);

  [[nodiscard]] ast::TypeNode *checkNameExpr(ast::NameExpr &expr);
  [[nodiscard]] ast::TypeNode *checkLiteralExpr(ast::LiteralExpr &expr);
  [[nodiscard]] ast::TypeNode *checkUnaryExpr(ast::UnaryExpr &expr);
  [[nodiscard]] ast::TypeNode *checkBinaryExpr(ast::BinaryExpr &expr);
  [[nodiscard]] ast::TypeNode *checkAssignExpr(ast::AssignExpr &expr);
  [[nodiscard]] ast::TypeNode *checkCallExpr(ast::CallExpr &expr);
  [[nodiscard]] ast::TypeNode *checkMemberExpr(ast::MemberExpr &expr);
  [[nodiscard]] ast::TypeNode *checkIndexExpr(ast::IndexExpr &expr);
  [[nodiscard]] ast::TypeNode *checkCastExpr(ast::CastExpr &expr);
  [[nodiscard]] ast::TypeNode *checkStructInitExpr(ast::StructInitExpr &expr);
  [[nodiscard]] ast::TypeNode *checkArrayExpr(ast::ArrayExpr &expr);
  [[nodiscard]] ast::TypeNode *checkSizeofExpr(ast::SizeofExpr &expr);

  //===--------------------------------------------------------------------===//
  // Type comparison / compatibility
  //===--------------------------------------------------------------------===//

  [[nodiscard]] TypeMatchKind compareTypes(const ast::TypeNode *lhs,
                                           const ast::TypeNode *rhs) const noexcept;

  [[nodiscard]] bool areTypesExactlyEqual(const ast::TypeNode *lhs,
                                          const ast::TypeNode *rhs) const noexcept;

  [[nodiscard]] bool areTypesCompatible(const ast::TypeNode *lhs,
                                        const ast::TypeNode *rhs) const noexcept;

  [[nodiscard]] bool isAssignable(const ast::TypeNode *targetType,
                                  const ast::TypeNode *valueType) const noexcept;

  [[nodiscard]] bool isCastAllowed(const ast::TypeNode *sourceType,
                                   const ast::TypeNode *targetType) const noexcept;

  [[nodiscard]] bool isConditionType(const ast::TypeNode *type) const noexcept;

  [[nodiscard]] bool isNumericType(const ast::TypeNode *type) const noexcept;
  [[nodiscard]] bool isIntegralType(const ast::TypeNode *type) const noexcept;
  [[nodiscard]] bool isFloatingType(const ast::TypeNode *type) const noexcept;
  [[nodiscard]] bool isBooleanType(const ast::TypeNode *type) const noexcept;
  [[nodiscard]] bool isVoidType(const ast::TypeNode *type) const noexcept;
  [[nodiscard]] bool isStringType(const ast::TypeNode *type) const noexcept;
  [[nodiscard]] bool isPointerType(const ast::TypeNode *type) const noexcept;
  [[nodiscard]] bool isArrayType(const ast::TypeNode *type) const noexcept;
  [[nodiscard]] bool isFunctionType(const ast::TypeNode *type) const noexcept;

  //===--------------------------------------------------------------------===//
  // Canonical / helper type access
  //===--------------------------------------------------------------------===//

  [[nodiscard]] ast::TypeNode *getBuiltinType(ast::BuiltinTypeKind kind);
  [[nodiscard]] const ast::TypeNode *getBuiltinType(ast::BuiltinTypeKind kind) const;

  [[nodiscard]] ast::TypeNode *getBoolType();
  [[nodiscard]] ast::TypeNode *getVoidType();
  [[nodiscard]] ast::TypeNode *getI32Type();
  [[nodiscard]] ast::TypeNode *getU64Type();
  [[nodiscard]] ast::TypeNode *getF64Type();
  [[nodiscard]] ast::TypeNode *getStrType();

  //===--------------------------------------------------------------------===//
  // Function-return context
  //===--------------------------------------------------------------------===//

  void setCurrentFunction(ast::FuncDecl *funcDecl) noexcept {
    CurrentFunction_ = funcDecl;
  }

  [[nodiscard]] ast::FuncDecl *getCurrentFunction() noexcept {
    return CurrentFunction_;
  }

  [[nodiscard]] const ast::FuncDecl *getCurrentFunction() const noexcept {
    return CurrentFunction_;
  }

  [[nodiscard]] bool isInsideFunction() const noexcept {
    return CurrentFunction_ != nullptr;
  }

  [[nodiscard]] ast::TypeNode *getCurrentFunctionReturnType() noexcept;
  [[nodiscard]] const ast::TypeNode *getCurrentFunctionReturnType() const noexcept;

  //===--------------------------------------------------------------------===//
  // Inferred expression-type cache
  //===--------------------------------------------------------------------===//

  void setInferredType(const ast::Expr *expr, ast::TypeNode *type) noexcept;
  [[nodiscard]] ast::TypeNode *getInferredType(const ast::Expr *expr) noexcept;
  [[nodiscard]] const ast::TypeNode *getInferredType(const ast::Expr *expr) const noexcept;
  void clearInferredTypes() noexcept;

  //===--------------------------------------------------------------------===//
  // Diagnostics helpers
  //===--------------------------------------------------------------------===//

  void diagnoseTypeMismatch(const ast::ASTNode &node,
                            const ast::TypeNode *expectedType,
                            const ast::TypeNode *actualType);

  void diagnoseInvalidOperandType(const ast::ASTNode &node,
                                  basic::StringRef operationName,
                                  const ast::TypeNode *operandType);

  void diagnoseInvalidBinaryOperandTypes(const ast::ASTNode &node,
                                         basic::StringRef operationName,
                                         const ast::TypeNode *lhsType,
                                         const ast::TypeNode *rhsType);

  void diagnoseUnknownType(const ast::ASTNode &node,
                           basic::StringRef typeName);

  void diagnoseUnknownName(const ast::ASTNode &node,
                           basic::StringRef name);

  void diagnoseError(const ast::ASTNode &node,
                     const char *message);

private:
  [[nodiscard]] ast::TypeNode *checkExprImpl(ast::Expr &expr);
  [[nodiscard]] ast::TypeNode *resolveNamedType(const ast::NamedTypeNode *type) const noexcept;

  [[nodiscard]] bool checkTypeIsComplete(const ast::TypeNode *type) const noexcept;
  [[nodiscard]] bool checkCallArgumentTypes(const ast::CallExpr &expr,
                                            const ast::FunctionTypeNode *functionType);

  [[nodiscard]] bool checkStructInitFields(const ast::StructInitExpr &expr,
                                           const ast::StructDecl *structDecl);

  [[nodiscard]] ast::BuiltinTypeKind getBuiltinKind(const ast::TypeNode *type) const noexcept;

private:
  Sema &Sema_;
  basic::DiagnosticEngine &Diagnostics_;
  SymbolTable &Symbols_;
  ast::FuncDecl *CurrentFunction_ = nullptr;
  std::unordered_map<const ast::Expr *, ast::TypeNode *> InferredExprTypes_;
  std::unordered_map<std::uint8_t, ast::TypeNode *> BuiltinTypeCache_;
};

} // namespace sema
} // namespace veyra

#endif // VEYRA_SEMA_TYPECHECKER_H