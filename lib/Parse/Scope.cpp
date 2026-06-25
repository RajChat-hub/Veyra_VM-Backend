//===--- Scope.cpp - Veyra Parser Scope Tracking --------------------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation unit for lightweight parser-scope tracking in the Veyra
// compiler toolchain. This file provides lexical scope queries, visible-name
// lookup, scope stack management, and structural parser context support for
// recursive-descent parsing.
//
//===----------------------------------------------------------------------===//

#include "veyra/Parse/Scope.h"

namespace veyra {
namespace parse {

//===----------------------------------------------------------------------===//
// String helpers
//===----------------------------------------------------------------------===//

const char *toString(ScopeKind kind) noexcept {
  switch (kind) {
    case ScopeKind::Invalid:
      return "Invalid";
    case ScopeKind::File:
      return "File";
    case ScopeKind::Module:
      return "Module";
    case ScopeKind::Function:
      return "Function";
    case ScopeKind::Block:
      return "Block";
    case ScopeKind::Loop:
      return "Loop";
    case ScopeKind::Struct:
      return "Struct";
    case ScopeKind::Enum:
      return "Enum";
    default:
      return "Unknown";
  }
}

const char *toString(ScopeSymbolKind kind) noexcept {
  switch (kind) {
    case ScopeSymbolKind::Invalid:
      return "Invalid";
    case ScopeSymbolKind::LocalVariable:
      return "LocalVariable";
    case ScopeSymbolKind::ImmutableLocal:
      return "ImmutableLocal";
    case ScopeSymbolKind::Parameter:
      return "Parameter";
    case ScopeSymbolKind::Function:
      return "Function";
    case ScopeSymbolKind::TypeAlias:
      return "TypeAlias";
    case ScopeSymbolKind::Struct:
      return "Struct";
    case ScopeSymbolKind::Enum:
      return "Enum";
    case ScopeSymbolKind::Field:
      return "Field";
    case ScopeSymbolKind::Import:
      return "Import";
    default:
      return "Unknown";
  }
}

//===----------------------------------------------------------------------===//
// Scope
//===----------------------------------------------------------------------===//

bool Scope::containsLocal(basic::StringRef name) const noexcept {
  return findLocal(name) != nullptr;
}

const ScopeSymbol *Scope::findLocal(basic::StringRef name) const noexcept {
  for (const auto &symbol : Symbols_) {
    if (symbol.getName() == name) {
      return &symbol;
    }
  }
  return nullptr;
}

ScopeSymbol *Scope::findLocal(basic::StringRef name) noexcept {
  for (auto &symbol : Symbols_) {
    if (symbol.getName() == name) {
      return &symbol;
    }
  }
  return nullptr;
}

const ScopeSymbol *Scope::findVisible(basic::StringRef name) const noexcept {
  const Scope *scope = this;
  while (scope != nullptr) {
    if (const ScopeSymbol *symbol = scope->findLocal(name)) {
      return symbol;
    }
    scope = scope->getParent();
  }
  return nullptr;
}

ScopeSymbol *Scope::findVisible(basic::StringRef name) noexcept {
  Scope *scope = this;
  while (scope != nullptr) {
    if (ScopeSymbol *symbol = scope->findLocal(name)) {
      return symbol;
    }
    scope = scope->getParent();
  }
  return nullptr;
}

std::size_t Scope::getDepth() const noexcept {
  std::size_t depth = 0;
  const Scope *scope = Parent_;
  while (scope != nullptr) {
    ++depth;
    scope = scope->getParent();
  }
  return depth;
}

const Scope *Scope::getNearestAncestor(ScopeKind kind) const noexcept {
  const Scope *scope = this;
  while (scope != nullptr) {
    if (scope->getKind() == kind) {
      return scope;
    }
    scope = scope->getParent();
  }
  return nullptr;
}

Scope *Scope::getNearestAncestor(ScopeKind kind) noexcept {
  Scope *scope = this;
  while (scope != nullptr) {
    if (scope->getKind() == kind) {
      return scope;
    }
    scope = scope->getParent();
  }
  return nullptr;
}

//===----------------------------------------------------------------------===//
// ScopeStack
//===----------------------------------------------------------------------===//

Scope &ScopeStack::push(ScopeKind kind) {
  Scope *parent = Scopes_.empty() ? nullptr : &Scopes_.back();
  Scopes_.emplace_back(kind, parent);
  return Scopes_.back();
}

void ScopeStack::pop() noexcept {
  if (!Scopes_.empty()) {
    Scopes_.pop_back();
  }
}

bool ScopeStack::isInside(ScopeKind kind) const noexcept {
  for (auto it = Scopes_.rbegin(); it != Scopes_.rend(); ++it) {
    if (it->getKind() == kind) {
      return true;
    }
  }
  return false;
}

std::size_t ScopeStack::getDepth() const noexcept {
  return Scopes_.size();
}

const ScopeSymbol *ScopeStack::findVisible(basic::StringRef name) const noexcept {
  const Scope *scope = current();
  if (scope == nullptr) {
    return nullptr;
  }
  return scope->findVisible(name);
}

ScopeSymbol *ScopeStack::findVisible(basic::StringRef name) noexcept {
  Scope *scope = current();
  if (scope == nullptr) {
    return nullptr;
  }
  return scope->findVisible(name);
}

} // namespace parse
} // namespace veyra