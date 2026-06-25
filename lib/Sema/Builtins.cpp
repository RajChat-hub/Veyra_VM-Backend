//===--- Builtins.cpp - Veyra Semantic Builtin Registry --------------------===//
//
// This file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation of the semantic builtin registry for the Veyra compiler
// toolchain.
//
//===----------------------------------------------------------------------===//

#include "veyra/Sema/Builtins.h"

namespace veyra {
namespace sema {

const char *toString(BuiltinEntityKind kind) noexcept {
  switch (kind) {
  case BuiltinEntityKind::Invalid:
    return "Invalid";
  case BuiltinEntityKind::Type:
    return "Type";
  case BuiltinEntityKind::Function:
    return "Function";
  case BuiltinEntityKind::Constant:
    return "Constant";
  }
  return "Invalid";
}

const char *toString(BuiltinFunctionKind kind) noexcept {
  switch (kind) {
  case BuiltinFunctionKind::Invalid:
    return "Invalid";
  case BuiltinFunctionKind::Print:
    return "Print";
  case BuiltinFunctionKind::PrintLn:
    return "PrintLn";
  case BuiltinFunctionKind::Panic:
    return "Panic";
  case BuiltinFunctionKind::SizeOfValue:
    return "SizeOfValue";
  case BuiltinFunctionKind::StrLen:
    return "StrLen";
  case BuiltinFunctionKind::ToI32:
    return "ToI32";
  case BuiltinFunctionKind::ToI64:
    return "ToI64";
  case BuiltinFunctionKind::ToU64:
    return "ToU64";
  case BuiltinFunctionKind::ToF64:
    return "ToF64";
  }
  return "Invalid";
}

Builtins::Builtins() {
  resetToDefaults();
}

void Builtins::resetToDefaults() {
  clear();

  addBuiltinType(ast::BuiltinTypeKind::Void, "void");
  addBuiltinType(ast::BuiltinTypeKind::Bool, "bool");
  addBuiltinType(ast::BuiltinTypeKind::I8, "i8");
  addBuiltinType(ast::BuiltinTypeKind::I16, "i16");
  addBuiltinType(ast::BuiltinTypeKind::I32, "i32");
  addBuiltinType(ast::BuiltinTypeKind::I64, "i64");
  addBuiltinType(ast::BuiltinTypeKind::U8, "u8");
  addBuiltinType(ast::BuiltinTypeKind::U16, "u16");
  addBuiltinType(ast::BuiltinTypeKind::U32, "u32");
  addBuiltinType(ast::BuiltinTypeKind::U64, "u64");
  addBuiltinType(ast::BuiltinTypeKind::F32, "f32");
  addBuiltinType(ast::BuiltinTypeKind::F64, "f64");
  addBuiltinType(ast::BuiltinTypeKind::Str, "str");

  addBuiltinFunction(makeBuiltinFunction(BuiltinFunctionKind::Print));
  addBuiltinFunction(makeBuiltinFunction(BuiltinFunctionKind::PrintLn));
  addBuiltinFunction(makeBuiltinFunction(BuiltinFunctionKind::Panic));
  addBuiltinFunction(makeBuiltinFunction(BuiltinFunctionKind::SizeOfValue));
  addBuiltinFunction(makeBuiltinFunction(BuiltinFunctionKind::StrLen));
  addBuiltinFunction(makeBuiltinFunction(BuiltinFunctionKind::ToI32));
  addBuiltinFunction(makeBuiltinFunction(BuiltinFunctionKind::ToI64));
  addBuiltinFunction(makeBuiltinFunction(BuiltinFunctionKind::ToU64));
  addBuiltinFunction(makeBuiltinFunction(BuiltinFunctionKind::ToF64));
}

void Builtins::addBuiltinType(ast::BuiltinTypeKind typeKind,
                              basic::StringRef name) {
  if (typeKind == ast::BuiltinTypeKind::Invalid || name.empty()) {
    return;
  }

  if (find(name) != nullptr) {
    return;
  }

  addEntry(BuiltinEntry::makeType(typeKind, name));
}

void Builtins::addBuiltinFunction(const BuiltinFunction &function) {
  if (!function.isValid()) {
    return;
  }

  if (find(function.getName()) != nullptr) {
    return;
  }

  addEntry(BuiltinEntry::makeFunction(function));
}

void Builtins::addBuiltinFunction(BuiltinFunction &&function) {
  if (!function.isValid()) {
    return;
  }

  if (find(function.getName()) != nullptr) {
    return;
  }

  addEntry(BuiltinEntry::makeFunction(std::move(function)));
}

bool Builtins::contains(basic::StringRef name) const noexcept {
  return find(name) != nullptr;
}

const BuiltinEntry *Builtins::find(basic::StringRef name) const noexcept {
  for (const auto &entry : Entries_) {
    if (entry.getName() == name) {
      return &entry;
    }
  }
  return nullptr;
}

BuiltinEntry *Builtins::find(basic::StringRef name) noexcept {
  for (auto &entry : Entries_) {
    if (entry.getName() == name) {
      return &entry;
    }
  }
  return nullptr;
}

const BuiltinEntry *Builtins::findType(basic::StringRef name) const noexcept {
  const BuiltinEntry *entry = find(name);
  if (entry == nullptr || !entry->isType()) {
    return nullptr;
  }
  return entry;
}

BuiltinEntry *Builtins::findType(basic::StringRef name) noexcept {
  BuiltinEntry *entry = find(name);
  if (entry == nullptr || !entry->isType()) {
    return nullptr;
  }
  return entry;
}

const BuiltinEntry *Builtins::findFunction(basic::StringRef name) const noexcept {
  const BuiltinEntry *entry = find(name);
  if (entry == nullptr || !entry->isFunction()) {
    return nullptr;
  }
  return entry;
}

BuiltinEntry *Builtins::findFunction(basic::StringRef name) noexcept {
  BuiltinEntry *entry = find(name);
  if (entry == nullptr || !entry->isFunction()) {
    return nullptr;
  }
  return entry;
}

const BuiltinFunction *Builtins::findBuiltinFunction(
    BuiltinFunctionKind kind) const noexcept {
  for (const auto &entry : Entries_) {
    if (!entry.isFunction()) {
      continue;
    }
    if (entry.getFunction().getKind() == kind) {
      return &entry.getFunction();
    }
  }
  return nullptr;
}

BuiltinFunction *Builtins::findBuiltinFunction(
    BuiltinFunctionKind kind) noexcept {
  for (auto &entry : Entries_) {
    if (!entry.isFunction()) {
      continue;
    }
    if (entry.getFunction().getKind() == kind) {
      return &entry.getFunction();
    }
  }
  return nullptr;
}

bool Builtins::isBuiltinTypeName(basic::StringRef name) const noexcept {
  return findType(name) != nullptr;
}

bool Builtins::isBuiltinFunctionName(basic::StringRef name) const noexcept {
  return findFunction(name) != nullptr;
}

basic::StringRef Builtins::getBuiltinTypeName(
    ast::BuiltinTypeKind kind) noexcept {
  switch (kind) {
  case ast::BuiltinTypeKind::Invalid:
    return basic::StringRef();
  case ast::BuiltinTypeKind::Void:
    return basic::StringRef("void");
  case ast::BuiltinTypeKind::Bool:
    return basic::StringRef("bool");
  case ast::BuiltinTypeKind::I8:
    return basic::StringRef("i8");
  case ast::BuiltinTypeKind::I16:
    return basic::StringRef("i16");
  case ast::BuiltinTypeKind::I32:
    return basic::StringRef("i32");
  case ast::BuiltinTypeKind::I64:
    return basic::StringRef("i64");
  case ast::BuiltinTypeKind::U8:
    return basic::StringRef("u8");
  case ast::BuiltinTypeKind::U16:
    return basic::StringRef("u16");
  case ast::BuiltinTypeKind::U32:
    return basic::StringRef("u32");
  case ast::BuiltinTypeKind::U64:
    return basic::StringRef("u64");
  case ast::BuiltinTypeKind::F32:
    return basic::StringRef("f32");
  case ast::BuiltinTypeKind::F64:
    return basic::StringRef("f64");
  case ast::BuiltinTypeKind::Str:
    return basic::StringRef("str");
  }
  return basic::StringRef();
}

BuiltinFunction Builtins::makeBuiltinFunction(BuiltinFunctionKind kind) {
  switch (kind) {
  case BuiltinFunctionKind::Invalid:
    return BuiltinFunction();

  case BuiltinFunctionKind::Print: {
    BuiltinFunction fn(BuiltinFunctionKind::Print,
                       "print",
                       ast::BuiltinTypeKind::Void);
    fn.addParam("value", ast::BuiltinTypeKind::Str);
    return fn;
  }

  case BuiltinFunctionKind::PrintLn: {
    BuiltinFunction fn(BuiltinFunctionKind::PrintLn,
                       "println",
                       ast::BuiltinTypeKind::Void);
    fn.addParam("value", ast::BuiltinTypeKind::Str);
    return fn;
  }

  case BuiltinFunctionKind::Panic: {
    BuiltinFunction fn(BuiltinFunctionKind::Panic,
                       "panic",
                       ast::BuiltinTypeKind::Void);
    fn.addParam("message", ast::BuiltinTypeKind::Str);
    return fn;
  }

  case BuiltinFunctionKind::SizeOfValue: {
    BuiltinFunction fn(BuiltinFunctionKind::SizeOfValue,
                       "sizeof_value",
                       ast::BuiltinTypeKind::U64);
    fn.addParam("value", ast::BuiltinTypeKind::U64);
    return fn;
  }

  case BuiltinFunctionKind::StrLen: {
    BuiltinFunction fn(BuiltinFunctionKind::StrLen,
                       "strlen",
                       ast::BuiltinTypeKind::U64);
    fn.addParam("value", ast::BuiltinTypeKind::Str);
    return fn;
  }

  case BuiltinFunctionKind::ToI32: {
    BuiltinFunction fn(BuiltinFunctionKind::ToI32,
                       "to_i32",
                       ast::BuiltinTypeKind::I32);
    fn.addParam("value", ast::BuiltinTypeKind::I64);
    return fn;
  }

  case BuiltinFunctionKind::ToI64: {
    BuiltinFunction fn(BuiltinFunctionKind::ToI64,
                       "to_i64",
                       ast::BuiltinTypeKind::I64);
    fn.addParam("value", ast::BuiltinTypeKind::I32);
    return fn;
  }

  case BuiltinFunctionKind::ToU64: {
    BuiltinFunction fn(BuiltinFunctionKind::ToU64,
                       "to_u64",
                       ast::BuiltinTypeKind::U64);
    fn.addParam("value", ast::BuiltinTypeKind::I64);
    return fn;
  }

  case BuiltinFunctionKind::ToF64: {
    BuiltinFunction fn(BuiltinFunctionKind::ToF64,
                       "to_f64",
                       ast::BuiltinTypeKind::F64);
    fn.addParam("value", ast::BuiltinTypeKind::I64);
    return fn;
  }
  }

  return BuiltinFunction();
}

} // namespace sema
} // namespace veyra