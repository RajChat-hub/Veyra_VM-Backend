//===--- Scope.h - Veyra Parser Scope Tracking ----------------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public parser-scope declarations for the Veyra compiler toolchain. This
// subsystem defines lightweight scope tracking used during recursive-descent
// parsing to model lexical nesting, declaration visibility, and structural
// parser context. It is intentionally simpler than semantic symbol tables and
// exists to support parser correctness, local redeclaration checks, and clean
// grammar-driven scope transitions.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_PARSE_SCOPE_H
#define VEYRA_PARSE_SCOPE_H

#include "veyra/Basic/StringRef.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace parse {

enum class ScopeKind : std::uint8_t {
  Invalid = 0,
  File,
  Module,
  Function,
  Block,
  Loop,
  Struct,
  Enum
};

[[nodiscard]] const char *toString(ScopeKind kind) noexcept;

enum class ScopeSymbolKind : std::uint8_t {
  Invalid = 0,
  LocalVariable,
  ImmutableLocal,
  Parameter,
  Function,
  TypeAlias,
  Struct,
  Enum,
  Field,
  Import
};

[[nodiscard]] const char *toString(ScopeSymbolKind kind) noexcept;

class ScopeSymbol final {
public:
  ScopeSymbol() = default;

  ScopeSymbol(basic::StringRef name,
              ScopeSymbolKind kind) noexcept
      : Name_(name.str()),
        Kind_(kind) {}

  [[nodiscard]] basic::StringRef getName() const noexcept {
    return basic::StringRef(Name_);
  }

  void setName(basic::StringRef name) {
    Name_ = name.str();
  }

  [[nodiscard]] ScopeSymbolKind getKind() const noexcept {
    return Kind_;
  }

  void setKind(ScopeSymbolKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Kind_ != ScopeSymbolKind::Invalid && !Name_.empty();
  }

private:
  std::string Name_;
  ScopeSymbolKind Kind_ = ScopeSymbolKind::Invalid;
};

class Scope final {
public:
  explicit Scope(ScopeKind kind = ScopeKind::Invalid,
                 Scope *parent = nullptr) noexcept
      : Kind_(kind),
        Parent_(parent) {}

  Scope(const Scope &) = delete;
  Scope &operator=(const Scope &) = delete;

  Scope(Scope &&) = default;
  Scope &operator=(Scope &&) = default;

  ~Scope() = default;

  [[nodiscard]] ScopeKind getKind() const noexcept {
    return Kind_;
  }

  void setKind(ScopeKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] Scope *getParent() noexcept {
    return Parent_;
  }

  [[nodiscard]] const Scope *getParent() const noexcept {
    return Parent_;
  }

  void setParent(Scope *parent) noexcept {
    Parent_ = parent;
  }

  [[nodiscard]] bool hasParent() const noexcept {
    return Parent_ != nullptr;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Kind_ != ScopeKind::Invalid;
  }

  [[nodiscard]] bool isFileScope() const noexcept {
    return Kind_ == ScopeKind::File;
  }

  [[nodiscard]] bool isModuleScope() const noexcept {
    return Kind_ == ScopeKind::Module;
  }

  [[nodiscard]] bool isFunctionScope() const noexcept {
    return Kind_ == ScopeKind::Function;
  }

  [[nodiscard]] bool isBlockScope() const noexcept {
    return Kind_ == ScopeKind::Block;
  }

  [[nodiscard]] bool isLoopScope() const noexcept {
    return Kind_ == ScopeKind::Loop;
  }

  [[nodiscard]] bool isStructScope() const noexcept {
    return Kind_ == ScopeKind::Struct;
  }

  [[nodiscard]] bool isEnumScope() const noexcept {
    return Kind_ == ScopeKind::Enum;
  }

  [[nodiscard]] std::size_t getSymbolCount() const noexcept {
    return Symbols_.size();
  }

  [[nodiscard]] bool empty() const noexcept {
    return Symbols_.empty();
  }

  void clear() noexcept {
    Symbols_.clear();
  }

  [[nodiscard]] const std::vector<ScopeSymbol> &getSymbols() const noexcept {
    return Symbols_;
  }

  [[nodiscard]] std::vector<ScopeSymbol> &getSymbols() noexcept {
    return Symbols_;
  }

  void addSymbol(const ScopeSymbol &symbol) {
    Symbols_.push_back(symbol);
  }

  void addSymbol(ScopeSymbol &&symbol) {
    Symbols_.push_back(std::move(symbol));
  }

  void addSymbol(basic::StringRef name, ScopeSymbolKind kind) {
    Symbols_.emplace_back(name, kind);
  }

  [[nodiscard]] bool containsLocal(basic::StringRef name) const noexcept;
  [[nodiscard]] const ScopeSymbol *findLocal(basic::StringRef name) const noexcept;
  [[nodiscard]] ScopeSymbol *findLocal(basic::StringRef name) noexcept;

  [[nodiscard]] const ScopeSymbol *findVisible(basic::StringRef name) const noexcept;
  [[nodiscard]] ScopeSymbol *findVisible(basic::StringRef name) noexcept;

  [[nodiscard]] bool containsVisible(basic::StringRef name) const noexcept {
    return findVisible(name) != nullptr;
  }

  [[nodiscard]] std::size_t getDepth() const noexcept;
  [[nodiscard]] const Scope *getNearestAncestor(ScopeKind kind) const noexcept;
  [[nodiscard]] Scope *getNearestAncestor(ScopeKind kind) noexcept;

private:
  ScopeKind Kind_ = ScopeKind::Invalid;
  Scope *Parent_ = nullptr;
  std::vector<ScopeSymbol> Symbols_;
};

class ScopeStack final {
public:
  ScopeStack() = default;

  ScopeStack(const ScopeStack &) = delete;
  ScopeStack &operator=(const ScopeStack &) = delete;

  ScopeStack(ScopeStack &&) = default;
  ScopeStack &operator=(ScopeStack &&) = default;

  ~ScopeStack() = default;

  [[nodiscard]] bool empty() const noexcept {
    return Scopes_.empty();
  }

  [[nodiscard]] std::size_t size() const noexcept {
    return Scopes_.size();
  }

  void clear() noexcept {
    Scopes_.clear();
  }

  [[nodiscard]] Scope *current() noexcept {
    if (Scopes_.empty()) {
      return nullptr;
    }
    return &Scopes_.back();
  }

  [[nodiscard]] const Scope *current() const noexcept {
    if (Scopes_.empty()) {
      return nullptr;
    }
    return &Scopes_.back();
  }

  [[nodiscard]] Scope *root() noexcept {
    if (Scopes_.empty()) {
      return nullptr;
    }
    return &Scopes_.front();
  }

  [[nodiscard]] const Scope *root() const noexcept {
    if (Scopes_.empty()) {
      return nullptr;
    }
    return &Scopes_.front();
  }

  Scope &push(ScopeKind kind);
  void pop() noexcept;

  [[nodiscard]] bool isInside(ScopeKind kind) const noexcept;
  [[nodiscard]] std::size_t getDepth() const noexcept;

  [[nodiscard]] const ScopeSymbol *findVisible(basic::StringRef name) const noexcept;
  [[nodiscard]] ScopeSymbol *findVisible(basic::StringRef name) noexcept;

private:
  std::vector<Scope> Scopes_;
};

class ScopeGuard final {
public:
  ScopeGuard(ScopeStack &stack, ScopeKind kind)
      : Stack_(stack),
        Active_(true) {
    Stack_.push(kind);
  }

  ScopeGuard(const ScopeGuard &) = delete;
  ScopeGuard &operator=(const ScopeGuard &) = delete;

  ~ScopeGuard() {
    if (Active_) {
      Stack_.pop();
    }
  }

  void dismiss() noexcept {
    Active_ = false;
  }

private:
  ScopeStack &Stack_;
  bool Active_ = false;
};

} // namespace parse
} // namespace veyra

#endif // VEYRA_PARSE_SCOPE_H