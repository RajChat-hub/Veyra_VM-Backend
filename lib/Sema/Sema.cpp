//===--- Sema.cpp - Veyra Semantic Analysis Driver -------------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Semantic-analysis driver implementation for the Veyra compiler toolchain.
//
//===----------------------------------------------------------------------===//

#include "veyra/Sema/Sema.h"

namespace veyra {
namespace sema {

Sema::Sema(ast::ASTContext &astContext,
           basic::DiagnosticEngine &diagnostics) noexcept
    : ASTContext_(astContext),
      Diagnostics_(diagnostics),
      Symbols_(),
      Builtins_(),
      TypeChecker_(*this, diagnostics, Symbols_),
      ConstraintSystem_(TypeChecker_) {}

//===----------------------------------------------------------------------===//
// Global semantic entry points
//===----------------------------------------------------------------------===//

bool Sema::analyze() {
  HadError_ = false;
  ConstraintSystem_.clear();

  installBuiltins();

  if (Symbols_.empty()) {
    Symbols_.pushScope(SymbolScopeKind::Global);
  }

  bool ok = true;

  for (auto &modulePtr : ASTContext_.getModules()) {
    if (!modulePtr) {
      continue;
    }

    if (!analyzeModule(*modulePtr)) {
      ok = false;
    }
  }

  const ConstraintResult result = ConstraintSystem_.solve();
  if (result.failed()) {
    ok = false;
    HadError_ = true;
  }

  return ok && !HadError_;
}

bool Sema::analyzeModule(ast::Module &module) {
  return analyzeModuleImpl(module);
}

bool Sema::analyzeDecl(ast::Decl &decl) {
  return analyzeDeclImpl(decl);
}

bool Sema::analyzeStmt(ast::Stmt &stmt) {
  return analyzeStmtImpl(stmt);
}

bool Sema::analyzeExpr(ast::Expr &expr) {
  return analyzeExprImpl(expr);
}

bool Sema::analyzeTypeNode(ast::TypeNode &typeNode) {
  return analyzeTypeNodeImpl(typeNode);
}

//===----------------------------------------------------------------------===//
// Symbol registration
//===----------------------------------------------------------------------===//

void Sema::installBuiltins() {
  if (BuiltinsInstalled_) {
    return;
  }

  if (Symbols_.empty()) {
    Symbols_.pushScope(SymbolScopeKind::Global);
  }

  Builtins_.resetToDefaults();

  for (const auto &entry : Builtins_.getEntries()) {
    if (!entry.isValid()) {
      continue;
    }

    if (entry.isType()) {
      declareBuiltinType(entry.getTypeKind(), entry.getName());
      continue;
    }

    if (entry.isFunction()) {
      declareBuiltinFunction(entry.getFunction());
      continue;
    }
  }

  BuiltinsInstalled_ = true;
}

bool Sema::registerModule(ast::Module &module) {
  bool ok = true;

  if (module.hasModuleDecl()) {
    ok = registerModuleDecl(*module.getModuleDecl()) && ok;
  }

  for (auto &importDecl : module.getImports()) {
    if (!importDecl) {
      continue;
    }
    ok = registerImportDecl(*importDecl) && ok;
  }

  for (auto &decl : module.getTopLevelDecls()) {
    if (!decl) {
      continue;
    }
    ok = registerTopLevelDecl(*decl) && ok;
  }

  return ok;
}

bool Sema::registerTopLevelDecl(ast::Decl &decl) {
  return registerDeclImpl(decl);
}

bool Sema::registerDecl(ast::Decl &decl) {
  return registerDeclImpl(decl);
}

bool Sema::registerModuleDecl(ast::ModuleDecl &decl) {
  return declareSymbol(decl.getQualifiedName(), SymbolKind::Module, &decl, nullptr);
}

bool Sema::registerImportDecl(ast::ImportDecl &decl) {
  return declareSymbol(decl.getQualifiedName(), SymbolKind::Import, &decl, nullptr);
}

bool Sema::registerTypeAliasDecl(ast::TypeAliasDecl &decl) {
  return declareSymbol(decl.getName(), SymbolKind::TypeAlias, &decl,
                       decl.getAliasedType());
}

bool Sema::registerConstDecl(ast::ConstDecl &decl) {
  return declareSymbol(decl.getName(), SymbolKind::Constant, &decl,
                       decl.getType());
}

bool Sema::registerFuncDecl(ast::FuncDecl &decl) {
  return declareSymbol(decl.getName(), SymbolKind::Function, &decl,
                       decl.getReturnType());
}

bool Sema::registerStructDecl(ast::StructDecl &decl) {
  return declareSymbol(decl.getName(), SymbolKind::Struct, &decl, nullptr);
}

bool Sema::registerEnumDecl(ast::EnumDecl &decl) {
  return declareSymbol(decl.getName(), SymbolKind::Enum, &decl, nullptr);
}

bool Sema::registerFieldDecl(ast::FieldDecl &decl) {
  return declareSymbol(decl.getName(), SymbolKind::Field, &decl,
                       decl.getType());
}

bool Sema::registerParamDecl(ast::ParamDecl &decl) {
  return declareSymbol(decl.getName(), SymbolKind::Parameter, &decl,
                       decl.getType());
}

bool Sema::registerLetStmt(ast::LetStmt &stmt) {
  return declareSymbol(stmt.getName(),
                       SymbolKind::ImmutableLocal,
                       nullptr,
                       stmt.getType());
}

bool Sema::registerVarStmt(ast::VarStmt &stmt) {
  return declareSymbol(stmt.getName(),
                       SymbolKind::MutableLocal,
                       nullptr,
                       stmt.getType());
}

//===----------------------------------------------------------------------===//
// Lookup helpers
//===----------------------------------------------------------------------===//

const Symbol *Sema::lookup(basic::StringRef name,
                           LookupKind kind) const noexcept {
  return NameLookup::lookupOne(Symbols_, name, kind);
}

const Symbol *Sema::lookupValue(basic::StringRef name) const noexcept {
  return NameLookup::lookupValue(Symbols_, name);
}

const Symbol *Sema::lookupType(basic::StringRef name) const noexcept {
  return NameLookup::lookupType(Symbols_, name);
}

const Symbol *Sema::lookupFunction(basic::StringRef name) const noexcept {
  return NameLookup::lookupFunction(Symbols_, name);
}

const ast::FieldDecl *Sema::lookupField(const ast::StructDecl *structDecl,
                                        basic::StringRef fieldName) const noexcept {
  return NameLookup::lookupField(structDecl, fieldName);
}

//===----------------------------------------------------------------------===//
// Scope helpers
//===----------------------------------------------------------------------===//

SymbolScope &Sema::pushScope(SymbolScopeKind kind) {
  return Symbols_.pushScope(kind);
}

void Sema::popScope() noexcept {
  Symbols_.popScope();
}

//===----------------------------------------------------------------------===//
// Semantic declaration helpers
//===----------------------------------------------------------------------===//

bool Sema::declareSymbol(basic::StringRef name,
                         SymbolKind kind,
                         ast::Decl *decl,
                         ast::TypeNode *type) {
  Symbol symbol(name, kind, decl);
  symbol.setType(type);
  return declareSymbol(std::move(symbol));
}

bool Sema::declareSymbol(Symbol symbol) {
  if (!symbol.isValid()) {
    HadError_ = true;
    return false;
  }

  SymbolScope *scope = Symbols_.currentScope();
  if (scope == nullptr) {
    Symbols_.pushScope(SymbolScopeKind::Global);
    scope = Symbols_.currentScope();
  }

  if (scope == nullptr) {
    HadError_ = true;
    return false;
  }

  if (scope->containsLocal(symbol.getName())) {
    if (symbol.getDecl() != nullptr) {
      diagnoseRedeclaration(*symbol.getDecl(), symbol.getName());
    }
    HadError_ = true;
    return false;
  }

  const bool inserted = scope->insert(std::move(symbol));
  if (!inserted) {
    HadError_ = true;
  }
  return inserted;
}

//===----------------------------------------------------------------------===//
// Diagnostics helpers
//===----------------------------------------------------------------------===//

void Sema::diagnoseError(const ast::ASTNode & /*node*/,
                         const char * /*message*/) {
  HadError_ = true;
}

void Sema::diagnoseRedeclaration(const ast::ASTNode & /*node*/,
                                 basic::StringRef /*name*/) {
  HadError_ = true;
}

void Sema::diagnoseUnknownName(const ast::ASTNode & /*node*/,
                               basic::StringRef /*name*/) {
  HadError_ = true;
}

void Sema::diagnoseUnknownType(const ast::ASTNode & /*node*/,
                               basic::StringRef /*name*/) {
  HadError_ = true;
}

//===----------------------------------------------------------------------===//
// Internal analysis helpers
//===----------------------------------------------------------------------===//

bool Sema::analyzeModuleImpl(ast::Module &module) {
  installBuiltins();

  if (Symbols_.empty()) {
    Symbols_.pushScope(SymbolScopeKind::Global);
  }

  bool ok = true;

  ok = registerModule(module) && ok;

  SymbolScopeGuard moduleScope(Symbols_, SymbolScopeKind::Module);

  if (module.hasModuleDecl()) {
    ok = analyzeDecl(*module.getModuleDecl()) && ok;
  }

  for (auto &importDecl : module.getImports()) {
    if (!importDecl) {
      continue;
    }
    ok = analyzeDecl(*importDecl) && ok;
  }

  for (auto &decl : module.getTopLevelDecls()) {
    if (!decl) {
      continue;
    }
    ok = analyzeDecl(*decl) && ok;
  }

  return ok && !HadError_;
}

bool Sema::analyzeDeclImpl(ast::Decl &decl) {
  const SymbolKind symbolKind = classifyDeclSymbolKind(decl);
  if (symbolKind == SymbolKind::Invalid) {
    return false;
  }

  switch (decl.getKind()) {
  case ast::ASTNodeKind::ModuleDecl:
  case ast::ASTNodeKind::ImportDecl:
    return true;

  case ast::ASTNodeKind::TypeAliasDecl:
    return TypeChecker_.checkTypeAliasDecl(
        static_cast<ast::TypeAliasDecl &>(decl));

  case ast::ASTNodeKind::ConstDecl:
    return TypeChecker_.checkConstDecl(
        static_cast<ast::ConstDecl &>(decl));

  case ast::ASTNodeKind::FuncDecl: {
    auto &funcDecl = static_cast<ast::FuncDecl &>(decl);

    SymbolScopeGuard functionScope(Symbols_, SymbolScopeKind::Function);
    ast::FuncDecl *oldFunction = CurrentFunction_;
    setCurrentFunction(&funcDecl);

    bool ok = true;

    for (auto &param : funcDecl.getParams()) {
      if (!param) {
        continue;
      }
      ok = registerParamDecl(*param) && ok;
    }

    ok = TypeChecker_.checkFuncDecl(funcDecl) && ok;

    setCurrentFunction(oldFunction);
    return ok;
  }

  case ast::ASTNodeKind::StructDecl: {
    auto &structDecl = static_cast<ast::StructDecl &>(decl);
    SymbolScopeGuard structScope(Symbols_, SymbolScopeKind::Struct);

    bool ok = true;
    for (auto &field : structDecl.getFields()) {
      if (!field) {
        continue;
      }
      ok = registerFieldDecl(*field) && ok;
      ok = TypeChecker_.checkFieldDecl(*field) && ok;
    }

    ok = TypeChecker_.checkStructDecl(structDecl) && ok;
    return ok;
  }

  case ast::ASTNodeKind::EnumDecl:
    return TypeChecker_.checkEnumDecl(
        static_cast<ast::EnumDecl &>(decl));

  case ast::ASTNodeKind::FieldDecl:
    return TypeChecker_.checkFieldDecl(
        static_cast<ast::FieldDecl &>(decl));

  case ast::ASTNodeKind::ParamDecl:
    return TypeChecker_.checkParamDecl(
        static_cast<ast::ParamDecl &>(decl));

  default:
    diagnoseError(decl, "unsupported declaration node in semantic analysis");
    return false;
  }
}

bool Sema::analyzeStmtImpl(ast::Stmt &stmt) {
  switch (stmt.getKind()) {
  case ast::ASTNodeKind::BlockStmt: {
    SymbolScopeGuard blockScope(Symbols_, SymbolScopeKind::Block);
    return TypeChecker_.checkBlockStmt(static_cast<ast::BlockStmt &>(stmt));
  }

  case ast::ASTNodeKind::IfStmt:
    return TypeChecker_.checkIfStmt(static_cast<ast::IfStmt &>(stmt));

  case ast::ASTNodeKind::WhileStmt: {
    SymbolScopeGuard loopScope(Symbols_, SymbolScopeKind::Block);
    return TypeChecker_.checkWhileStmt(static_cast<ast::WhileStmt &>(stmt));
  }

  case ast::ASTNodeKind::ForStmt: {
    SymbolScopeGuard loopScope(Symbols_, SymbolScopeKind::Block);
    return TypeChecker_.checkForStmt(static_cast<ast::ForStmt &>(stmt));
  }

  case ast::ASTNodeKind::ReturnStmt:
    return TypeChecker_.checkReturnStmt(static_cast<ast::ReturnStmt &>(stmt));

  case ast::ASTNodeKind::BreakStmt:
    return TypeChecker_.checkBreakStmt(static_cast<ast::BreakStmt &>(stmt));

  case ast::ASTNodeKind::ContinueStmt:
    return TypeChecker_.checkContinueStmt(static_cast<ast::ContinueStmt &>(stmt));

  case ast::ASTNodeKind::ExprStmt:
    return TypeChecker_.checkExprStmt(static_cast<ast::ExprStmt &>(stmt));

  case ast::ASTNodeKind::LetStmt: {
    auto &letStmt = static_cast<ast::LetStmt &>(stmt);
    bool ok = registerLetStmt(letStmt);
    ok = TypeChecker_.checkLetStmt(letStmt) && ok;
    return ok;
  }

  case ast::ASTNodeKind::VarStmt: {
    auto &varStmt = static_cast<ast::VarStmt &>(stmt);
    bool ok = registerVarStmt(varStmt);
    ok = TypeChecker_.checkVarStmt(varStmt) && ok;
    return ok;
  }

  default:
    diagnoseError(stmt, "unsupported statement node in semantic analysis");
    return false;
  }
}

bool Sema::analyzeExprImpl(ast::Expr &expr) {
  return TypeChecker_.checkExpr(expr);
}

bool Sema::analyzeTypeNodeImpl(ast::TypeNode &typeNode) {
  return TypeChecker_.checkTypeNode(typeNode);
}

//===----------------------------------------------------------------------===//
// Internal registration helpers
//===----------------------------------------------------------------------===//

bool Sema::registerDeclImpl(ast::Decl &decl) {
  switch (decl.getKind()) {
  case ast::ASTNodeKind::ModuleDecl:
    return registerModuleDecl(static_cast<ast::ModuleDecl &>(decl));
  case ast::ASTNodeKind::ImportDecl:
    return registerImportDecl(static_cast<ast::ImportDecl &>(decl));
  case ast::ASTNodeKind::TypeAliasDecl:
    return registerTypeAliasDecl(static_cast<ast::TypeAliasDecl &>(decl));
  case ast::ASTNodeKind::ConstDecl:
    return registerConstDecl(static_cast<ast::ConstDecl &>(decl));
  case ast::ASTNodeKind::FuncDecl:
    return registerFuncDecl(static_cast<ast::FuncDecl &>(decl));
  case ast::ASTNodeKind::StructDecl:
    return registerStructDecl(static_cast<ast::StructDecl &>(decl));
  case ast::ASTNodeKind::EnumDecl:
    return registerEnumDecl(static_cast<ast::EnumDecl &>(decl));
  case ast::ASTNodeKind::FieldDecl:
    return registerFieldDecl(static_cast<ast::FieldDecl &>(decl));
  case ast::ASTNodeKind::ParamDecl:
    return registerParamDecl(static_cast<ast::ParamDecl &>(decl));
  default:
    diagnoseError(decl, "unsupported declaration registration");
    return false;
  }
}

bool Sema::declareBuiltinType(ast::BuiltinTypeKind typeKind,
                              basic::StringRef name) {
  if (typeKind == ast::BuiltinTypeKind::Invalid || name.empty()) {
    return false;
  }

  Symbol symbol(name, SymbolKind::TypeAlias, nullptr);
  symbol.setType(TypeChecker_.getBuiltinType(typeKind));
  return declareSymbol(std::move(symbol));
}

bool Sema::declareBuiltinFunction(const BuiltinFunction &function) {
  if (!function.isValid()) {
    return false;
  }

  Symbol symbol(function.getName(), SymbolKind::Function, nullptr);
  return declareSymbol(std::move(symbol));
}

} // namespace sema
} // namespace veyra