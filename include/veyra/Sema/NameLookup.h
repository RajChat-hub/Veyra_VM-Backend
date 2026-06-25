//===--- NameLookup.h - Veyra Semantic Name Lookup ------------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public semantic name-lookup declarations for the Veyra compiler toolchain.
// This subsystem defines stable name-resolution queries over semantic symbol
// tables and AST containers, supporting declaration binding, expression name
// resolution, type lookup, member lookup, diagnostics, and later VIR lowering.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_SEMA_NAMELOOKUP_H
#define VEYRA_SEMA_NAMELOOKUP_H

#include "veyra/AST/Decl.h"
#include "veyra/AST/Expr.h"
#include "veyra/AST/Module.h"
#include "veyra/AST/Type.h"
#include "veyra/Basic/StringRef.h"
#include "veyra/Sema/SymbolTable.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace veyra {
namespace sema {

enum class LookupKind : std::uint8_t {
  Invalid = 0,
  Any,
  Value,
  Type,
  Function,
  Member
};

[[nodiscard]] const char *toString(LookupKind kind) noexcept;

class LookupResult final {
public:
  LookupResult() = default;

  explicit LookupResult(const Symbol *symbol) {
    if (symbol != nullptr) {
      Matches_.push_back(symbol);
    }
  }

  [[nodiscard]] bool empty() const noexcept {
    return Matches_.empty();
  }

  [[nodiscard]] std::size_t size() const noexcept {
    return Matches_.size();
  }

  [[nodiscard]] bool hasSingleResult() const noexcept {
    return Matches_.size() == 1;
  }

  [[nodiscard]] bool hasMultipleResults() const noexcept {
    return Matches_.size() > 1;
  }

  [[nodiscard]] const std::vector<const Symbol *> &getMatches() const noexcept {
    return Matches_;
  }

  [[nodiscard]] const Symbol *front() const noexcept {
    if (Matches_.empty()) {
      return nullptr;
    }
    return Matches_.front();
  }

  void clear() noexcept {
    Matches_.clear();
  }

  void add(const Symbol *symbol) {
    if (symbol != nullptr) {
      Matches_.push_back(symbol);
    }
  }

private:
  std::vector<const Symbol *> Matches_;
};

class NameLookup final {
public:
  NameLookup() = delete;

  [[nodiscard]] static LookupResult lookup(const SymbolTable &symbols,
                                           basic::StringRef name,
                                           LookupKind kind = LookupKind::Any) noexcept;

  [[nodiscard]] static const Symbol *lookupOne(const SymbolTable &symbols,
                                               basic::StringRef name,
                                               LookupKind kind = LookupKind::Any) noexcept;

  [[nodiscard]] static const Symbol *lookupLocal(const SymbolTable &symbols,
                                                 basic::StringRef name,
                                                 LookupKind kind = LookupKind::Any) noexcept;

  [[nodiscard]] static const Symbol *lookupVisible(const SymbolTable &symbols,
                                                   basic::StringRef name,
                                                   LookupKind kind = LookupKind::Any) noexcept;

  [[nodiscard]] static const Symbol *lookupValue(const SymbolTable &symbols,
                                                 basic::StringRef name) noexcept;

  [[nodiscard]] static const Symbol *lookupType(const SymbolTable &symbols,
                                                basic::StringRef name) noexcept;

  [[nodiscard]] static const Symbol *lookupFunction(const SymbolTable &symbols,
                                                    basic::StringRef name) noexcept;

  [[nodiscard]] static LookupResult lookupMember(const ast::StructDecl *structDecl,
                                                 basic::StringRef memberName) noexcept;

  [[nodiscard]] static const ast::FieldDecl *lookupField(const ast::StructDecl *structDecl,
                                                         basic::StringRef fieldName) noexcept;

  [[nodiscard]] static LookupResult lookupEnumVariant(const ast::EnumDecl *enumDecl,
                                                      basic::StringRef variantName) noexcept;

  [[nodiscard]] static bool symbolMatchesKind(const Symbol &symbol,
                                              LookupKind kind) noexcept;

  [[nodiscard]] static bool isValueLookupKind(LookupKind kind) noexcept;
  [[nodiscard]] static bool isTypeLookupKind(LookupKind kind) noexcept;
  [[nodiscard]] static bool isMemberLookupKind(LookupKind kind) noexcept;
};

} // namespace sema
} // namespace veyra

#endif // VEYRA_SEMA_NAMELOOKUP_H