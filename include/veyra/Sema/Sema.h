//===--- Sema.h - Veyra Semantic Analysis Driver ---------------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public semantic-analysis declarations for the Veyra compiler toolchain.
// This subsystem defines the main semantic-analysis driver that coordinates
// symbol registration, name lookup, builtin installation, type checking,
// constraint solving, and semantic diagnostics over the Veyra AST.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_SEMA_SEMA_H
#define VEYRA_SEMA_SEMA_H

#include "veyra/AST/ASTContext.h"
#include "veyra/AST/Decl.h"
#include "veyra/AST/Expr.h"
#include "veyra/AST/Module.h"
#include "veyra/AST/Stmt.h"
#include "veyra/AST/Type.h"
#include "veyra/Basic/Diagnostics.h"
#include "veyra/Basic/SourceManager.h"
#include "veyra/Sema/Builtins.h"
#include "veyra/Sema/ConstraintSystem.h"
#include "veyra/Sema/NameLookup.h"
#include "veyra/Sema/SymbolTable.h"
#include "veyra/Sema/TypeChecker.h"

#include <cstddef>
#include <cstdint>
#include <memory>

namespace veyra {
namespace sema {

class Sema final {
public:
  Sema(ast::ASTContext &astContext,
       basic::DiagnosticEngine &diagnostics) noexcept;

  Sema(const Sema &) = delete;
  Sema &operator=(const Sema &) = delete;

  Sema(Sema &&) = delete;
  Sema &operator=(Sema &&) = delete;

  ~Sema() = default;

  //===--------------------------------------------------------------------===//
  // Core accessors
  //===--------------------------------------------------------------------===//

  [[nodiscard]] ast::ASTContext &getASTContext() noexcept {
    return ASTContext_;
  }

  [[nodiscard]] const ast::ASTContext &getASTContext() const noexcept {
    return ASTContext_;
  }

  [[nodiscard]] basic::DiagnosticEngine &getDiagnostics() noexcept {
    return Diagnostics_;
  }

  [[nodiscard]] const basic::DiagnosticEngine &getDiagnostics() const noexcept {
    return Diagnostics_;
  }

  [[nodiscard]] basic::SourceManager &getSourceManager() noexcept {
    return ASTContext_.getSourceManager();
  }

  [[nodiscard]] const basic::SourceManager &getSourceManager() const noexcept {
    return ASTContext_.getSourceManager();
  }

  [[nodiscard]] SymbolTable &getSymbolTable() noexcept {
    return Symbols_;
  }

  [[nodiscard]] const SymbolTable &getSymbolTable() const noexcept {
    return Symbols_;
  }

  [[nodiscard]] Builtins &getBuiltins() noexcept {
    return Builtins_;
  }

  [[nodiscard]] const Builtins &getBuiltins() const noexcept {
    return Builtins_;
  }

  [[nodiscard]] TypeChecker &getTypeChecker() noexcept {
    return TypeChecker_;
  }

  [[nodiscard]] const TypeChecker &getTypeChecker() const noexcept {
    return TypeChecker_;
  }

  [[nodiscard]] ConstraintSystem &getConstraintSystem() noexcept {
    return ConstraintSystem_;
  }

  [[nodiscard]] const ConstraintSystem &getConstraintSystem() const noexcept {
    return ConstraintSystem_;
  }

  //===--------------------------------------------------------------------===//
  // Global semantic entry points
  //===--------------------------------------------------------------------===//

  [[nodiscard]] bool analyze();
  [[nodiscard]] bool analyzeModule(ast::Module &module);
  [[nodiscard]] bool analyzeDecl(ast::Decl &decl);
  [[nodiscard]] bool analyzeStmt(ast::Stmt &stmt);
  [[nodiscard]] bool analyzeExpr(ast::Expr &expr);
  [[nodiscard]] bool analyzeTypeNode(ast::TypeNode &typeNode);

  //===--------------------------------------------------------------------===//
  // Symbol registration
  //===--------------------------------------------------------------------===//

  void installBuiltins();
  [[nodiscard]] bool registerModule(ast::Module &module);
  [[nodiscard]] bool registerTopLevelDecl(ast::Decl &decl);
  [[nodiscard]] bool registerDecl(ast::Decl &decl);

  [[nodiscard]] bool registerModuleDecl(ast::ModuleDecl &decl);
  [[nodiscard]] bool registerImportDecl(ast::ImportDecl &decl);
  [[nodiscard]] bool registerTypeAliasDecl(ast::TypeAliasDecl &decl);
  [[nodiscard]] bool registerConstDecl(ast::ConstDecl &decl);
  [[nodiscard]] bool registerFuncDecl(ast::FuncDecl &decl);
  [[nodiscard]] bool registerStructDecl(ast::StructDecl &decl);
  [[nodiscard]] bool registerEnumDecl(ast::EnumDecl &decl);
  [[nodiscard]] bool registerFieldDecl(ast::FieldDecl &decl);
  [[nodiscard]] bool registerParamDecl(ast::ParamDecl &decl);
  [[nodiscard]] bool registerLetStmt(ast::LetStmt &stmt);
  [[nodiscard]] bool registerVarStmt(ast::VarStmt &stmt);

  //===--------------------------------------------------------------------===//
  // Lookup helpers
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const Symbol *lookup(basic::StringRef name,
                                     LookupKind kind = LookupKind::Any) const noexcept;

  [[nodiscard]] const Symbol *lookupValue(basic::StringRef name) const noexcept;
  [[nodiscard]] const Symbol *lookupType(basic::StringRef name) const noexcept;
  [[nodiscard]] const Symbol *lookupFunction(basic::StringRef name) const noexcept;

  [[nodiscard]] const ast::FieldDecl *lookupField(const ast::StructDecl *structDecl,
                                                  basic::StringRef fieldName) const noexcept;

  //===--------------------------------------------------------------------===//
  // Scope helpers
  //===--------------------------------------------------------------------===//

  SymbolScope &pushScope(SymbolScopeKind kind);
  void popScope() noexcept;

  [[nodiscard]] SymbolScope *currentScope() noexcept {
    return Symbols_.currentScope();
  }

  [[nodiscard]] const SymbolScope *currentScope() const noexcept {
    return Symbols_.currentScope();
  }

  [[nodiscard]] bool isInsideFunction() const noexcept {
    return CurrentFunction_ != nullptr;
  }

  [[nodiscard]] ast::FuncDecl *getCurrentFunction() noexcept {
    return CurrentFunction_;
  }

  [[nodiscard]] const ast::FuncDecl *getCurrentFunction() const noexcept {
    return CurrentFunction_;
  }

  void setCurrentFunction(ast::FuncDecl *funcDecl) noexcept {
    CurrentFunction_ = funcDecl;
    TypeChecker_.setCurrentFunction(funcDecl);
  }

  //===--------------------------------------------------------------------===//
  // Semantic declaration helpers
  //===--------------------------------------------------------------------===//

  [[nodiscard]] bool declareSymbol(basic::StringRef name,
                                   SymbolKind kind,
                                   ast::Decl *decl = nullptr,
                                   ast::TypeNode *type = nullptr);

  [[nodiscard]] bool declareSymbol(Symbol symbol);

  [[nodiscard]] SymbolKind classifyLocalBindingKind(bool isMutable) const noexcept {
    return isMutable ? SymbolKind::MutableLocal : SymbolKind::ImmutableLocal;
  }

  //===--------------------------------------------------------------------===//
  // Diagnostics helpers
  //===--------------------------------------------------------------------===//

  void diagnoseError(const ast::ASTNode &node,
                     const char *message);

  void diagnoseRedeclaration(const ast::ASTNode &node,
                             basic::StringRef name);

  void diagnoseUnknownName(const ast::ASTNode &node,
                           basic::StringRef name);

  void diagnoseUnknownType(const ast::ASTNode &node,
                           basic::StringRef name);

  //===--------------------------------------------------------------------===//
  // State queries
  //===--------------------------------------------------------------------===//

  [[nodiscard]] bool hadError() const noexcept {
    return HadError_;
  }

  void setHadError(bool value) noexcept {
    HadError_ = value;
  }

  [[nodiscard]] bool builtinsInstalled() const noexcept {
    return BuiltinsInstalled_;
  }

private:
  [[nodiscard]] bool analyzeModuleImpl(ast::Module &module);
  [[nodiscard]] bool analyzeDeclImpl(ast::Decl &decl);
  [[nodiscard]] bool analyzeStmtImpl(ast::Stmt &stmt);
  [[nodiscard]] bool analyzeExprImpl(ast::Expr &expr);
  [[nodiscard]] bool analyzeTypeNodeImpl(ast::TypeNode &typeNode);

  [[nodiscard]] bool registerDeclImpl(ast::Decl &decl);
  [[nodiscard]] bool declareBuiltinType(ast::BuiltinTypeKind typeKind,
                                        basic::StringRef name);
  [[nodiscard]] bool declareBuiltinFunction(const BuiltinFunction &function);

private:
  ast::ASTContext &ASTContext_;
  basic::DiagnosticEngine &Diagnostics_;
  SymbolTable Symbols_;
  Builtins Builtins_;
  TypeChecker TypeChecker_;
  ConstraintSystem ConstraintSystem_;
  ast::FuncDecl *CurrentFunction_ = nullptr;
  bool BuiltinsInstalled_ = false;
  bool HadError_ = false;
};

} // namespace sema
} // namespace veyra

#endif // VEYRA_SEMA_SEMA_H