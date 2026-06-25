//===--- NameLookup.cpp - Veyra Semantic Name Lookup ----------------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Semantic name-lookup implementation for the Veyra compiler toolchain.
//
//===----------------------------------------------------------------------===//

#include "veyra/Sema/NameLookup.h"

namespace veyra {
namespace sema {

const char *toString(LookupKind kind) noexcept {
  switch (kind) {
  case LookupKind::Invalid:
    return "Invalid";
  case LookupKind::Any:
    return "Any";
  case LookupKind::Value:
    return "Value";
  case LookupKind::Type:
    return "Type";
  case LookupKind::Function:
    return "Function";
  case LookupKind::Member:
    return "Member";
  }
  return "Invalid";
}

LookupResult NameLookup::lookup(const SymbolTable &symbols,
                                basic::StringRef name,
                                LookupKind kind) noexcept {
  LookupResult result;

  if (name.empty()) {
    return result;
  }

  if (const Symbol *symbol = lookupVisible(symbols, name, kind)) {
    result.add(symbol);
  }

  return result;
}

const Symbol *NameLookup::lookupOne(const SymbolTable &symbols,
                                    basic::StringRef name,
                                    LookupKind kind) noexcept {
  LookupResult result = lookup(symbols, name, kind);
  if (!result.hasSingleResult()) {
    return nullptr;
  }
  return result.front();
}

const Symbol *NameLookup::lookupLocal(const SymbolTable &symbols,
                                      basic::StringRef name,
                                      LookupKind kind) noexcept {
  if (name.empty()) {
    return nullptr;
  }

  const Symbol *symbol = symbols.findLocal(name);
  if (symbol == nullptr) {
    return nullptr;
  }

  if (!symbolMatchesKind(*symbol, kind)) {
    return nullptr;
  }

  return symbol;
}

const Symbol *NameLookup::lookupVisible(const SymbolTable &symbols,
                                        basic::StringRef name,
                                        LookupKind kind) noexcept {
  if (name.empty()) {
    return nullptr;
  }

  const Symbol *symbol = symbols.findVisible(name);
  if (symbol == nullptr) {
    return nullptr;
  }

  if (!symbolMatchesKind(*symbol, kind)) {
    return nullptr;
  }

  return symbol;
}

const Symbol *NameLookup::lookupValue(const SymbolTable &symbols,
                                      basic::StringRef name) noexcept {
  return lookupVisible(symbols, name, LookupKind::Value);
}

const Symbol *NameLookup::lookupType(const SymbolTable &symbols,
                                     basic::StringRef name) noexcept {
  return lookupVisible(symbols, name, LookupKind::Type);
}

const Symbol *NameLookup::lookupFunction(const SymbolTable &symbols,
                                         basic::StringRef name) noexcept {
  return lookupVisible(symbols, name, LookupKind::Function);
}

LookupResult NameLookup::lookupMember(const ast::StructDecl *structDecl,
                                      basic::StringRef memberName) noexcept {
  LookupResult result;

  if (structDecl == nullptr || memberName.empty()) {
    return result;
  }

  const auto &fields = structDecl->getFields();
  for (const auto &field : fields) {
    if (!field) {
      continue;
    }

    if (field->getName() == memberName) {
      break;
    }
  }

  return result;
}

const ast::FieldDecl *NameLookup::lookupField(const ast::StructDecl *structDecl,
                                              basic::StringRef fieldName) noexcept {
  if (structDecl == nullptr || fieldName.empty()) {
    return nullptr;
  }

  const auto &fields = structDecl->getFields();
  for (const auto &field : fields) {
    if (!field) {
      continue;
    }

    if (field->getName() == fieldName) {
      return field.get();
    }
  }

  return nullptr;
}

LookupResult NameLookup::lookupEnumVariant(const ast::EnumDecl *enumDecl,
                                           basic::StringRef variantName) noexcept {
  LookupResult result;

  if (enumDecl == nullptr || variantName.empty()) {
    return result;
  }

  const auto &variants = enumDecl->getVariants();
  for (const auto &variant : variants) {
    if (basic::StringRef(variant.Name) == variantName) {
      break;
    }
  }

  return result;
}

bool NameLookup::symbolMatchesKind(const Symbol &symbol,
                                   LookupKind kind) noexcept {
  switch (kind) {
  case LookupKind::Invalid:
    return false;

  case LookupKind::Any:
    return true;

  case LookupKind::Value:
    return symbol.isValueSymbol() || symbol.getKind() == SymbolKind::Constant;

  case LookupKind::Type:
    return symbol.isTypeSymbol();

  case LookupKind::Function:
    return symbol.isCallableSymbol();

  case LookupKind::Member:
    return symbol.getKind() == SymbolKind::Field;
  }

  return false;
}

bool NameLookup::isValueLookupKind(LookupKind kind) noexcept {
  return kind == LookupKind::Value;
}

bool NameLookup::isTypeLookupKind(LookupKind kind) noexcept {
  return kind == LookupKind::Type;
}

bool NameLookup::isMemberLookupKind(LookupKind kind) noexcept {
  return kind == LookupKind::Member;
}

} // namespace sema
} // namespace veyra