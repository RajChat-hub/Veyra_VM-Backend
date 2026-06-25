//===--- LowerToVIR.h - Veyra AST/Sema to VIR Lowering ---------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public lowering declarations for the Veyra compiler toolchain. This
// subsystem defines the stable AST/sema-to-VIR lowering interface used after
// semantic analysis and before VIR verification, printing, optimization, or
// target lowering. It provides a deterministic, typed, LLVM-friendly lowering
// driver for modules, declarations, statements, expressions, and types.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_VIR_LOWERTOVIR_H
#define VEYRA_VIR_LOWERTOVIR_H

#include "veyra/AST/ASTContext.h"
#include "veyra/AST/Decl.h"
#include "veyra/AST/Expr.h"
#include "veyra/AST/Module.h"
#include "veyra/AST/Stmt.h"
#include "veyra/AST/Type.h"
#include "veyra/Basic/Diagnostics.h"
#include "veyra/Basic/StringRef.h"
#include "veyra/Sema/Sema.h"
#include "veyra/VIR/VIRBuilder.h"
#include "veyra/VIR/VIRModule.h"
#include "veyra/VIR/VIRType.h"
#include "veyra/VIR/VIRValue.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>

namespace veyra {
namespace vir {

class LowerToVIR final {
public:
  LowerToVIR(ast::ASTContext &astContext,
             sema::Sema &sema,
             basic::DiagnosticEngine &diagnostics) noexcept;

  LowerToVIR(const LowerToVIR &) = delete;
  LowerToVIR &operator=(const LowerToVIR &) = delete;

  LowerToVIR(LowerToVIR &&) = delete;
  LowerToVIR &operator=(LowerToVIR &&) = delete;

  ~LowerToVIR() = default;

  //===--------------------------------------------------------------------===//
  // Core accessors
  //===--------------------------------------------------------------------===//

  [[nodiscard]] ast::ASTContext &getASTContext() noexcept {
    return ASTContext_;
  }

  [[nodiscard]] const ast::ASTContext &getASTContext() const noexcept {
    return ASTContext_;
  }

  [[nodiscard]] sema::Sema &getSema() noexcept {
    return Sema_;
  }

  [[nodiscard]] const sema::Sema &getSema() const noexcept {
    return Sema_;
  }

  [[nodiscard]] basic::DiagnosticEngine &getDiagnostics() noexcept {
    return Diagnostics_;
  }

  [[nodiscard]] const basic::DiagnosticEngine &getDiagnostics() const noexcept {
    return Diagnostics_;
  }

  [[nodiscard]] VIRBuilder &getBuilder() noexcept {
    return Builder_;
  }

  [[nodiscard]] const VIRBuilder &getBuilder() const noexcept {
    return Builder_;
  }

  [[nodiscard]] VIRModule *getCurrentVIRModule() noexcept {
    return CurrentModule_;
  }

  [[nodiscard]] const VIRModule *getCurrentVIRModule() const noexcept {
    return CurrentModule_;
  }

  [[nodiscard]] VIRFunction *getCurrentVIRFunction() noexcept {
    return CurrentFunction_;
  }

  [[nodiscard]] const VIRFunction *getCurrentVIRFunction() const noexcept {
    return CurrentFunction_;
  }

  [[nodiscard]] VIRBasicBlock *getCurrentBreakTarget() noexcept {
    return CurrentBreakTarget_;
  }

  [[nodiscard]] const VIRBasicBlock *getCurrentBreakTarget() const noexcept {
    return CurrentBreakTarget_;
  }

  [[nodiscard]] VIRBasicBlock *getCurrentContinueTarget() noexcept {
    return CurrentContinueTarget_;
  }

  [[nodiscard]] const VIRBasicBlock *getCurrentContinueTarget() const noexcept {
    return CurrentContinueTarget_;
  }

  //===--------------------------------------------------------------------===//
  // Top-level lowering entry points
  //===--------------------------------------------------------------------===//

  [[nodiscard]] std::unique_ptr<VIRModule> lower();
  [[nodiscard]] std::unique_ptr<VIRModule> lowerModule(ast::Module &module);

  [[nodiscard]] bool lowerDecl(ast::Decl &decl);
  [[nodiscard]] bool lowerStmt(ast::Stmt &stmt);
  [[nodiscard]] VIRValue *lowerExpr(ast::Expr &expr);
  [[nodiscard]] VIRType *lowerType(ast::TypeNode &typeNode);

  //===--------------------------------------------------------------------===//
  // Declaration lowering
  //===--------------------------------------------------------------------===//

  [[nodiscard]] bool lowerModuleDecl(ast::ModuleDecl &decl);
  [[nodiscard]] bool lowerImportDecl(ast::ImportDecl &decl);
  [[nodiscard]] bool lowerTypeAliasDecl(ast::TypeAliasDecl &decl);
  [[nodiscard]] bool lowerConstDecl(ast::ConstDecl &decl);
  [[nodiscard]] bool lowerFuncDecl(ast::FuncDecl &decl);
  [[nodiscard]] bool lowerStructDecl(ast::StructDecl &decl);
  [[nodiscard]] bool lowerEnumDecl(ast::EnumDecl &decl);
  [[nodiscard]] bool lowerFieldDecl(ast::FieldDecl &decl);
  [[nodiscard]] bool lowerParamDecl(ast::ParamDecl &decl);

  //===--------------------------------------------------------------------===//
  // Statement lowering
  //===--------------------------------------------------------------------===//

  [[nodiscard]] bool lowerBlockStmt(ast::BlockStmt &stmt);
  [[nodiscard]] bool lowerIfStmt(ast::IfStmt &stmt);
  [[nodiscard]] bool lowerWhileStmt(ast::WhileStmt &stmt);
  [[nodiscard]] bool lowerForStmt(ast::ForStmt &stmt);
  [[nodiscard]] bool lowerReturnStmt(ast::ReturnStmt &stmt);
  [[nodiscard]] bool lowerBreakStmt(ast::BreakStmt &stmt);
  [[nodiscard]] bool lowerContinueStmt(ast::ContinueStmt &stmt);
  [[nodiscard]] bool lowerExprStmt(ast::ExprStmt &stmt);
  [[nodiscard]] bool lowerLetStmt(ast::LetStmt &stmt);
  [[nodiscard]] bool lowerVarStmt(ast::VarStmt &stmt);

  //===--------------------------------------------------------------------===//
  // Expression lowering
  //===--------------------------------------------------------------------===//

  [[nodiscard]] VIRValue *lowerNameExpr(ast::NameExpr &expr);
  [[nodiscard]] VIRValue *lowerLiteralExpr(ast::LiteralExpr &expr);
  [[nodiscard]] VIRValue *lowerUnaryExpr(ast::UnaryExpr &expr);
  [[nodiscard]] VIRValue *lowerBinaryExpr(ast::BinaryExpr &expr);
  [[nodiscard]] VIRValue *lowerAssignExpr(ast::AssignExpr &expr);
  [[nodiscard]] VIRValue *lowerCallExpr(ast::CallExpr &expr);
  [[nodiscard]] VIRValue *lowerMemberExpr(ast::MemberExpr &expr);
  [[nodiscard]] VIRValue *lowerIndexExpr(ast::IndexExpr &expr);
  [[nodiscard]] VIRValue *lowerCastExpr(ast::CastExpr &expr);
  [[nodiscard]] VIRValue *lowerStructInitExpr(ast::StructInitExpr &expr);
  [[nodiscard]] VIRValue *lowerArrayExpr(ast::ArrayExpr &expr);
  [[nodiscard]] VIRValue *lowerSizeofExpr(ast::SizeofExpr &expr);

  //===--------------------------------------------------------------------===//
  // Type lowering helpers
  //===--------------------------------------------------------------------===//

  [[nodiscard]] VIRType *lowerBuiltinType(ast::BuiltinTypeNode &typeNode);
  [[nodiscard]] VIRType *lowerNamedType(ast::NamedTypeNode &typeNode);
  [[nodiscard]] VIRType *lowerPointerType(ast::PointerTypeNode &typeNode);
  [[nodiscard]] VIRType *lowerArrayType(ast::ArrayTypeNode &typeNode);
  [[nodiscard]] VIRType *lowerFunctionType(ast::FunctionTypeNode &typeNode);

  //===--------------------------------------------------------------------===//
  // Mapping / lookup helpers
  //===--------------------------------------------------------------------===//

  void mapDecl(const ast::Decl *decl, VIRValue *value) noexcept;
  [[nodiscard]] VIRValue *lookupDecl(const ast::Decl *decl) noexcept;
  [[nodiscard]] const VIRValue *lookupDecl(const ast::Decl *decl) const noexcept;

  void mapExpr(const ast::Expr *expr, VIRValue *value) noexcept;
  [[nodiscard]] VIRValue *lookupExpr(const ast::Expr *expr) noexcept;
  [[nodiscard]] const VIRValue *lookupExpr(const ast::Expr *expr) const noexcept;

  void mapType(const ast::TypeNode *typeNode, VIRType *type) noexcept;
  [[nodiscard]] VIRType *lookupType(const ast::TypeNode *typeNode) noexcept;
  [[nodiscard]] const VIRType *lookupType(const ast::TypeNode *typeNode) const noexcept;

  void clearMaps() noexcept;

  //===--------------------------------------------------------------------===//
  // Loop/control-flow context helpers
  //===--------------------------------------------------------------------===//

  void setCurrentVIRModule(VIRModule *module) noexcept {
    CurrentModule_ = module;
    Builder_.setModule(module);
  }

  void setCurrentVIRFunction(VIRFunction *function) noexcept {
    CurrentFunction_ = function;
    Builder_.setCurrentFunction(function);
  }

  void setCurrentBreakTarget(VIRBasicBlock *block) noexcept {
    CurrentBreakTarget_ = block;
  }

  void setCurrentContinueTarget(VIRBasicBlock *block) noexcept {
    CurrentContinueTarget_ = block;
  }

  [[nodiscard]] bool isInsideLoop() const noexcept {
    return CurrentBreakTarget_ != nullptr || CurrentContinueTarget_ != nullptr;
  }

  //===--------------------------------------------------------------------===//
  // Diagnostics / state
  //===--------------------------------------------------------------------===//

  [[nodiscard]] bool hadError() const noexcept {
    return HadError_;
  }

  void setHadError(bool value) noexcept {
    HadError_ = value;
  }

  void diagnoseError(const ast::ASTNode &node,
                     const char *message);

  void diagnoseError(const char *message);

private:
  [[nodiscard]] bool lowerModuleImpl(ast::Module &module);
  [[nodiscard]] bool lowerDeclImpl(ast::Decl &decl);
  [[nodiscard]] bool lowerStmtImpl(ast::Stmt &stmt);
  [[nodiscard]] VIRValue *lowerExprImpl(ast::Expr &expr);
  [[nodiscard]] VIRType *lowerTypeImpl(ast::TypeNode &typeNode);

  [[nodiscard]] VIRType *getOrCreateBuiltinType(ast::BuiltinTypeKind kind);
  [[nodiscard]] VIRValue *materializeAddressOf(VIRValue *value);
  [[nodiscard]] VIRValue *materializeLoad(VIRValue *address,
                                          basic::StringRef resultName = {});
  [[nodiscard]] VIRValue *materializeStore(VIRValue *address,
                                           VIRValue *value);

  [[nodiscard]] VIRBasicBlock *createBlockInCurrentFunction(
      basic::StringRef name);

  [[nodiscard]] VIRValue *createTemporaryValue(VIRType *type,
                                               basic::StringRef name = {});

private:
  ast::ASTContext &ASTContext_;
  sema::Sema &Sema_;
  basic::DiagnosticEngine &Diagnostics_;
  VIRBuilder Builder_;
  VIRModule *CurrentModule_ = nullptr;
  VIRFunction *CurrentFunction_ = nullptr;
  VIRBasicBlock *CurrentBreakTarget_ = nullptr;
  VIRBasicBlock *CurrentContinueTarget_ = nullptr;
  std::unordered_map<const ast::Decl *, VIRValue *> DeclValueMap_;
  std::unordered_map<const ast::Expr *, VIRValue *> ExprValueMap_;
  std::unordered_map<const ast::TypeNode *, VIRType *> TypeMap_;
  bool HadError_ = false;
};

} // namespace vir
} // namespace veyra

#endif // VEYRA_VIR_LOWERTOVIR_H