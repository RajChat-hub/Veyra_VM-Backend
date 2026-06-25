//===--- SymbolTable.h - Veyra Semantic Symbol Table ----------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public semantic symbol-table declarations for the Veyra compiler toolchain.
// This subsystem defines semantic symbols, semantic scopes, and a stable symbol
// table abstraction used by name lookup, declaration binding, type checking,
// semantic validation, diagnostics, and later VIR lowering.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_SEMA_SYMBOLTABLE_H
#define VEYRA_SEMA_SYMBOLTABLE_H

#include "veyra/AST/Decl.h"
#include "veyra/AST/Type.h"
#include "veyra/Basic/StringRef.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace veyra {
namespace sema {

enum class SymbolKind : std::uint8_t {
  Invalid = 0,

  Module,
  Import,

  TypeAlias,
  Struct,
  Enum,
  Field,

  Function,
  Parameter,

  Constant,
  ImmutableLocal,
  MutableLocal
};

[[nodiscard]] const char *toString(SymbolKind kind) noexcept;

enum class SymbolScopeKind : std::uint8_t {
  Invalid = 0,
  Global,
  Module,
  Function,
  Block,
  Struct,
  Enum
};

[[nodiscard]] const char *toString(SymbolScopeKind kind) noexcept;

//===----------------------------------------------------------------------===//
// Symbol
//===----------------------------------------------------------------------===//

class Symbol final {
public:
  Symbol() = default;

  Symbol(basic::StringRef name,
         SymbolKind kind) noexcept
      : Name_(name.str()),
        Kind_(kind) {}

  Symbol(basic::StringRef name,
         SymbolKind kind,
         ast::Decl *decl) noexcept
      : Name_(name.str()),
        Kind_(kind),
        Decl_(decl) {}

  [[nodiscard]] basic::StringRef getName() const noexcept {
    return basic::StringRef(Name_);
  }

  void setName(basic::StringRef name) {
    Name_ = name.str();
  }

  [[nodiscard]] SymbolKind getKind() const noexcept {
    return Kind_;
  }

  void setKind(SymbolKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] ast::Decl *getDecl() noexcept {
    return Decl_;
  }

  [[nodiscard]] const ast::Decl *getDecl() const noexcept {
    return Decl_;
  }

  void setDecl(ast::Decl *decl) noexcept {
    Decl_ = decl;
  }

  [[nodiscard]] ast::TypeNode *getType() noexcept {
    return Type_;
  }

  [[nodiscard]] const ast::TypeNode *getType() const noexcept {
    return Type_;
  }

  void setType(ast::TypeNode *type) noexcept {
    Type_ = type;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Kind_ != SymbolKind::Invalid && !Name_.empty();
  }

  [[nodiscard]] bool hasDecl() const noexcept {
    return Decl_ != nullptr;
  }

  [[nodiscard]] bool hasType() const noexcept {
    return Type_ != nullptr;
  }

  [[nodiscard]] bool isTypeSymbol() const noexcept {
    return Kind_ == SymbolKind::TypeAlias ||
           Kind_ == SymbolKind::Struct ||
           Kind_ == SymbolKind::Enum;
  }

  [[nodiscard]] bool isValueSymbol() const noexcept {
    return Kind_ == SymbolKind::Constant ||
           Kind_ == SymbolKind::ImmutableLocal ||
           Kind_ == SymbolKind::MutableLocal ||
           Kind_ == SymbolKind::Parameter;
  }

  [[nodiscard]] bool isCallableSymbol() const noexcept {
    return Kind_ == SymbolKind::Function;
  }

private:
  std::string Name_;
  SymbolKind Kind_ = SymbolKind::Invalid;
  ast::Decl *Decl_ = nullptr;
  ast::TypeNode *Type_ = nullptr;
};

//===----------------------------------------------------------------------===//
// Semantic scope
//===----------------------------------------------------------------------===//

class SymbolScope final {
public:
  explicit SymbolScope(SymbolScopeKind kind = SymbolScopeKind::Invalid,
                       SymbolScope *parent = nullptr) noexcept
      : Kind_(kind),
        Parent_(parent) {}

  SymbolScope(const SymbolScope &) = delete;
  SymbolScope &operator=(const SymbolScope &) = delete;

  SymbolScope(SymbolScope &&) = default;
  SymbolScope &operator=(SymbolScope &&) = default;

  ~SymbolScope() = default;

  [[nodiscard]] SymbolScopeKind getKind() const noexcept {
    return Kind_;
  }

  void setKind(SymbolScopeKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] SymbolScope *getParent() noexcept {
    return Parent_;
  }

  [[nodiscard]] const SymbolScope *getParent() const noexcept {
    return Parent_;
  }

  void setParent(SymbolScope *parent) noexcept {
    Parent_ = parent;
  }

  [[nodiscard]] bool hasParent() const noexcept {
    return Parent_ != nullptr;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Kind_ != SymbolScopeKind::Invalid;
  }

  [[nodiscard]] bool isGlobalScope() const noexcept {
    return Kind_ == SymbolScopeKind::Global;
  }

  [[nodiscard]] bool isModuleScope() const noexcept {
    return Kind_ == SymbolScopeKind::Module;
  }

  [[nodiscard]] bool isFunctionScope() const noexcept {
    return Kind_ == SymbolScopeKind::Function;
  }

  [[nodiscard]] bool isBlockScope() const noexcept {
    return Kind_ == SymbolScopeKind::Block;
  }

  [[nodiscard]] bool isStructScope() const noexcept {
    return Kind_ == SymbolScopeKind::Struct;
  }

  [[nodiscard]] bool isEnumScope() const noexcept {
    return Kind_ == SymbolScopeKind::Enum;
  }

  [[nodiscard]] std::size_t size() const noexcept {
    return OrderedSymbols_.size();
  }

  [[nodiscard]] bool empty() const noexcept {
    return OrderedSymbols_.empty();
  }

  void clear() noexcept {
    SymbolMap_.clear();
    OrderedSymbols_.clear();
  }

  [[nodiscard]] const std::vector<Symbol> &getSymbols() const noexcept {
    return OrderedSymbols_;
  }

  [[nodiscard]] std::vector<Symbol> &getSymbols() noexcept {
    return OrderedSymbols_;
  }

  [[nodiscard]] bool containsLocal(basic::StringRef name) const noexcept {
    return SymbolMap_.find(name.str()) != SymbolMap_.end();
  }

  [[nodiscard]] const Symbol *findLocal(basic::StringRef name) const noexcept {
    auto it = SymbolMap_.find(name.str());
    if (it == SymbolMap_.end()) {
      return nullptr;
    }
    return &OrderedSymbols_[it->second];
  }

  [[nodiscard]] Symbol *findLocal(basic::StringRef name) noexcept {
    auto it = SymbolMap_.find(name.str());
    if (it == SymbolMap_.end()) {
      return nullptr;
    }
    return &OrderedSymbols_[it->second];
  }

  [[nodiscard]] const Symbol *findVisible(basic::StringRef name) const noexcept {
    const SymbolScope *scope = this;
    while (scope != nullptr) {
      if (const Symbol *symbol = scope->findLocal(name)) {
        return symbol;
      }
      scope = scope->Parent_;
    }
    return nullptr;
  }

  [[nodiscard]] Symbol *findVisible(basic::StringRef name) noexcept {
    SymbolScope *scope = this;
    while (scope != nullptr) {
      if (Symbol *symbol = scope->findLocal(name)) {
        return symbol;
      }
      scope = scope->Parent_;
    }
    return nullptr;
  }

  [[nodiscard]] bool insert(const Symbol &symbol) {
    if (!symbol.isValid()) {
      return false;
    }

    const std::string key = symbol.getName().str();
    if (SymbolMap_.find(key) != SymbolMap_.end()) {
      return false;
    }

    const std::size_t index = OrderedSymbols_.size();
    OrderedSymbols_.push_back(symbol);
    SymbolMap_.emplace(key, index);
    return true;
  }

  [[nodiscard]] bool insert(Symbol &&symbol) {
    if (!symbol.isValid()) {
      return false;
    }

    const std::string key = symbol.getName().str();
    if (SymbolMap_.find(key) != SymbolMap_.end()) {
      return false;
    }

    const std::size_t index = OrderedSymbols_.size();
    OrderedSymbols_.push_back(std::move(symbol));
    SymbolMap_.emplace(key, index);
    return true;
  }

  [[nodiscard]] std::size_t getDepth() const noexcept {
    std::size_t depth = 0;
    const SymbolScope *scope = Parent_;
    while (scope != nullptr) {
      ++depth;
      scope = scope->Parent_;
    }
    return depth;
  }

  [[nodiscard]] const SymbolScope *getNearestAncestor(SymbolScopeKind kind) const noexcept {
    const SymbolScope *scope = this;
    while (scope != nullptr) {
      if (scope->getKind() == kind) {
        return scope;
      }
      scope = scope->Parent_;
    }
    return nullptr;
  }

  [[nodiscard]] SymbolScope *getNearestAncestor(SymbolScopeKind kind) noexcept {
    SymbolScope *scope = this;
    while (scope != nullptr) {
      if (scope->getKind() == kind) {
        return scope;
      }
      scope = scope->Parent_;
    }
    return nullptr;
  }

private:
  SymbolScopeKind Kind_ = SymbolScopeKind::Invalid;
  SymbolScope *Parent_ = nullptr;
  std::unordered_map<std::string, std::size_t> SymbolMap_;
  std::vector<Symbol> OrderedSymbols_;
};

//===----------------------------------------------------------------------===//
// Symbol table stack
//===----------------------------------------------------------------------===//

class SymbolTable final {
public:
  SymbolTable() = default;

  SymbolTable(const SymbolTable &) = delete;
  SymbolTable &operator=(const SymbolTable &) = delete;

  SymbolTable(SymbolTable &&) = default;
  SymbolTable &operator=(SymbolTable &&) = default;

  ~SymbolTable() = default;

  [[nodiscard]] bool empty() const noexcept {
    return Scopes_.empty();
  }

  [[nodiscard]] std::size_t size() const noexcept {
    return Scopes_.size();
  }

  void clear() noexcept {
    Scopes_.clear();
  }

  [[nodiscard]] SymbolScope *currentScope() noexcept {
    if (Scopes_.empty()) {
      return nullptr;
    }
    return &Scopes_.back();
  }

  [[nodiscard]] const SymbolScope *currentScope() const noexcept {
    if (Scopes_.empty()) {
      return nullptr;
    }
    return &Scopes_.back();
  }

  [[nodiscard]] SymbolScope *rootScope() noexcept {
    if (Scopes_.empty()) {
      return nullptr;
    }
    return &Scopes_.front();
  }

  [[nodiscard]] const SymbolScope *rootScope() const noexcept {
    if (Scopes_.empty()) {
      return nullptr;
    }
    return &Scopes_.front();
  }

  SymbolScope &pushScope(SymbolScopeKind kind) {
    SymbolScope *parent = currentScope();
    Scopes_.emplace_back(kind, parent);
    return Scopes_.back();
  }

  void popScope() noexcept {
    if (!Scopes_.empty()) {
      Scopes_.pop_back();
    }
  }

  [[nodiscard]] bool isInside(SymbolScopeKind kind) const noexcept {
    const SymbolScope *scope = currentScope();
    while (scope != nullptr) {
      if (scope->getKind() == kind) {
        return true;
      }
      scope = scope->getParent();
    }
    return false;
  }

  [[nodiscard]] std::size_t getDepth() const noexcept {
    if (Scopes_.empty()) {
      return 0;
    }
    return Scopes_.size() - 1;
  }

  [[nodiscard]] bool declare(const Symbol &symbol) {
    SymbolScope *scope = currentScope();
    if (scope == nullptr) {
      return false;
    }
    return scope->insert(symbol);
  }

  [[nodiscard]] bool declare(Symbol &&symbol) {
    SymbolScope *scope = currentScope();
    if (scope == nullptr) {
      return false;
    }
    return scope->insert(std::move(symbol));
  }

  [[nodiscard]] const Symbol *findLocal(basic::StringRef name) const noexcept {
    const SymbolScope *scope = currentScope();
    if (scope == nullptr) {
      return nullptr;
    }
    return scope->findLocal(name);
  }

  [[nodiscard]] Symbol *findLocal(basic::StringRef name) noexcept {
    SymbolScope *scope = currentScope();
    if (scope == nullptr) {
      return nullptr;
    }
    return scope->findLocal(name);
  }

  [[nodiscard]] const Symbol *findVisible(basic::StringRef name) const noexcept {
    const SymbolScope *scope = currentScope();
    if (scope == nullptr) {
      return nullptr;
    }
    return scope->findVisible(name);
  }

  [[nodiscard]] Symbol *findVisible(basic::StringRef name) noexcept {
    SymbolScope *scope = currentScope();
    if (scope == nullptr) {
      return nullptr;
    }
    return scope->findVisible(name);
  }

private:
  std::vector<SymbolScope> Scopes_;
};

//===----------------------------------------------------------------------===//
// Scope guard
//===----------------------------------------------------------------------===//

class SymbolScopeGuard final {
public:
  SymbolScopeGuard(SymbolTable &symbolTable,
                   SymbolScopeKind kind)
      : SymbolTable_(symbolTable),
        Active_(true) {
    SymbolTable_.pushScope(kind);
  }

  SymbolScopeGuard(const SymbolScopeGuard &) = delete;
  SymbolScopeGuard &operator=(const SymbolScopeGuard &) = delete;

  ~SymbolScopeGuard() {
    if (Active_) {
      SymbolTable_.popScope();
    }
  }

  void dismiss() noexcept {
    Active_ = false;
  }

private:
  SymbolTable &SymbolTable_;
  bool Active_ = false;
};

//===----------------------------------------------------------------------===//
// Classification helpers
//===----------------------------------------------------------------------===//

[[nodiscard]] SymbolKind classifyDeclSymbolKind(const ast::Decl &decl) noexcept;

} // namespace sema
} // namespace veyra

#endif // VEYRA_SEMA_SYMBOLTABLE_H