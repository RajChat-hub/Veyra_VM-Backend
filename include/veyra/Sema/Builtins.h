//===--- Builtins.h - Veyra Semantic Builtin Registry ----------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public semantic builtin declarations for the Veyra compiler toolchain.
// This subsystem defines the stable builtin-type and builtin-function registry
// used by semantic analysis, name lookup, type checking, constant evaluation,
// diagnostics, and later VIR lowering.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_SEMA_BUILTINS_H
#define VEYRA_SEMA_BUILTINS_H

#include "veyra/AST/Type.h"
#include "veyra/Basic/StringRef.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace sema {

enum class BuiltinEntityKind : std::uint8_t {
  Invalid = 0,
  Type,
  Function,
  Constant
};

[[nodiscard]] const char *toString(BuiltinEntityKind kind) noexcept;

enum class BuiltinFunctionKind : std::uint16_t {
  Invalid = 0,

  // I/O / runtime-facing placeholders for early compiler integration.
  Print,
  PrintLn,
  Panic,

  // Memory / pointer / size helpers.
  SizeOfValue,

  // String-oriented helpers.
  StrLen,

  // Numeric conversion helpers.
  ToI32,
  ToI64,
  ToU64,
  ToF64
};

[[nodiscard]] const char *toString(BuiltinFunctionKind kind) noexcept;

//===----------------------------------------------------------------------===//
// Builtin function parameter
//===----------------------------------------------------------------------===//

class BuiltinFunctionParam final {
public:
  BuiltinFunctionParam() = default;

  BuiltinFunctionParam(basic::StringRef name,
                       ast::BuiltinTypeKind typeKind) noexcept
      : Name_(name.str()),
        TypeKind_(typeKind) {}

  [[nodiscard]] basic::StringRef getName() const noexcept {
    return basic::StringRef(Name_);
  }

  void setName(basic::StringRef name) {
    Name_ = name.str();
  }

  [[nodiscard]] ast::BuiltinTypeKind getTypeKind() const noexcept {
    return TypeKind_;
  }

  void setTypeKind(ast::BuiltinTypeKind kind) noexcept {
    TypeKind_ = kind;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return !Name_.empty() && TypeKind_ != ast::BuiltinTypeKind::Invalid;
  }

private:
  std::string Name_;
  ast::BuiltinTypeKind TypeKind_ = ast::BuiltinTypeKind::Invalid;
};

//===----------------------------------------------------------------------===//
// Builtin function
//===----------------------------------------------------------------------===//

class BuiltinFunction final {
public:
  BuiltinFunction() = default;

  BuiltinFunction(BuiltinFunctionKind kind,
                  basic::StringRef name,
                  ast::BuiltinTypeKind returnType) noexcept
      : Kind_(kind),
        Name_(name.str()),
        ReturnType_(returnType) {}

  [[nodiscard]] BuiltinFunctionKind getKind() const noexcept {
    return Kind_;
  }

  void setKind(BuiltinFunctionKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] basic::StringRef getName() const noexcept {
    return basic::StringRef(Name_);
  }

  void setName(basic::StringRef name) {
    Name_ = name.str();
  }

  [[nodiscard]] ast::BuiltinTypeKind getReturnType() const noexcept {
    return ReturnType_;
  }

  void setReturnType(ast::BuiltinTypeKind typeKind) noexcept {
    ReturnType_ = typeKind;
  }

  [[nodiscard]] const std::vector<BuiltinFunctionParam> &getParams() const noexcept {
    return Params_;
  }

  [[nodiscard]] std::vector<BuiltinFunctionParam> &getParams() noexcept {
    return Params_;
  }

  void addParam(const BuiltinFunctionParam &param) {
    Params_.push_back(param);
  }

  void addParam(BuiltinFunctionParam &&param) {
    Params_.push_back(std::move(param));
  }

  void addParam(basic::StringRef name, ast::BuiltinTypeKind typeKind) {
    Params_.emplace_back(name, typeKind);
  }

  [[nodiscard]] std::size_t getParamCount() const noexcept {
    return Params_.size();
  }

  [[nodiscard]] bool hasParams() const noexcept {
    return !Params_.empty();
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Kind_ != BuiltinFunctionKind::Invalid && !Name_.empty();
  }

private:
  BuiltinFunctionKind Kind_ = BuiltinFunctionKind::Invalid;
  std::string Name_;
  ast::BuiltinTypeKind ReturnType_ = ast::BuiltinTypeKind::Invalid;
  std::vector<BuiltinFunctionParam> Params_;
};

//===----------------------------------------------------------------------===//
// Builtin registry entry
//===----------------------------------------------------------------------===//

class BuiltinEntry final {
public:
  BuiltinEntry() = default;

  static BuiltinEntry makeType(ast::BuiltinTypeKind typeKind,
                               basic::StringRef name) {
    BuiltinEntry entry;
    entry.EntityKind_ = BuiltinEntityKind::Type;
    entry.Name_ = name.str();
    entry.TypeKind_ = typeKind;
    return entry;
  }

  static BuiltinEntry makeFunction(const BuiltinFunction &function) {
    BuiltinEntry entry;
    entry.EntityKind_ = BuiltinEntityKind::Function;
    entry.Name_ = function.getName().str();
    entry.Function_ = function;
    return entry;
  }

  static BuiltinEntry makeFunction(BuiltinFunction &&function) {
    BuiltinEntry entry;
    entry.EntityKind_ = BuiltinEntityKind::Function;
    entry.Name_ = function.getName().str();
    entry.Function_ = std::move(function);
    return entry;
  }

  [[nodiscard]] BuiltinEntityKind getEntityKind() const noexcept {
    return EntityKind_;
  }

  void setEntityKind(BuiltinEntityKind kind) noexcept {
    EntityKind_ = kind;
  }

  [[nodiscard]] basic::StringRef getName() const noexcept {
    return basic::StringRef(Name_);
  }

  void setName(basic::StringRef name) {
    Name_ = name.str();
  }

  [[nodiscard]] ast::BuiltinTypeKind getTypeKind() const noexcept {
    return TypeKind_;
  }

  void setTypeKind(ast::BuiltinTypeKind kind) noexcept {
    TypeKind_ = kind;
  }

  [[nodiscard]] const BuiltinFunction &getFunction() const noexcept {
    return Function_;
  }

  [[nodiscard]] BuiltinFunction &getFunction() noexcept {
    return Function_;
  }

  void setFunction(const BuiltinFunction &function) {
    Function_ = function;
  }

  void setFunction(BuiltinFunction &&function) {
    Function_ = std::move(function);
  }

  [[nodiscard]] bool isValid() const noexcept {
    return EntityKind_ != BuiltinEntityKind::Invalid && !Name_.empty();
  }

  [[nodiscard]] bool isType() const noexcept {
    return EntityKind_ == BuiltinEntityKind::Type;
  }

  [[nodiscard]] bool isFunction() const noexcept {
    return EntityKind_ == BuiltinEntityKind::Function;
  }

private:
  BuiltinEntityKind EntityKind_ = BuiltinEntityKind::Invalid;
  std::string Name_;
  ast::BuiltinTypeKind TypeKind_ = ast::BuiltinTypeKind::Invalid;
  BuiltinFunction Function_;
};

//===----------------------------------------------------------------------===//
// Builtins registry
//===----------------------------------------------------------------------===//

class Builtins final {
public:
  Builtins();

  [[nodiscard]] bool empty() const noexcept {
    return Entries_.empty();
  }

  [[nodiscard]] std::size_t size() const noexcept {
    return Entries_.size();
  }

  void clear() noexcept {
    Entries_.clear();
  }

  void resetToDefaults();

  [[nodiscard]] const std::vector<BuiltinEntry> &getEntries() const noexcept {
    return Entries_;
  }

  [[nodiscard]] std::vector<BuiltinEntry> &getEntries() noexcept {
    return Entries_;
  }

  void addEntry(const BuiltinEntry &entry) {
    Entries_.push_back(entry);
  }

  void addEntry(BuiltinEntry &&entry) {
    Entries_.push_back(std::move(entry));
  }

  void addBuiltinType(ast::BuiltinTypeKind typeKind,
                      basic::StringRef name);

  void addBuiltinFunction(const BuiltinFunction &function);

  void addBuiltinFunction(BuiltinFunction &&function);

  [[nodiscard]] bool contains(basic::StringRef name) const noexcept;
  [[nodiscard]] const BuiltinEntry *find(basic::StringRef name) const noexcept;
  [[nodiscard]] BuiltinEntry *find(basic::StringRef name) noexcept;

  [[nodiscard]] const BuiltinEntry *findType(basic::StringRef name) const noexcept;
  [[nodiscard]] BuiltinEntry *findType(basic::StringRef name) noexcept;

  [[nodiscard]] const BuiltinEntry *findFunction(basic::StringRef name) const noexcept;
  [[nodiscard]] BuiltinEntry *findFunction(basic::StringRef name) noexcept;

  [[nodiscard]] const BuiltinFunction *findBuiltinFunction(
      BuiltinFunctionKind kind) const noexcept;

  [[nodiscard]] BuiltinFunction *findBuiltinFunction(
      BuiltinFunctionKind kind) noexcept;

  [[nodiscard]] bool isBuiltinTypeName(basic::StringRef name) const noexcept;
  [[nodiscard]] bool isBuiltinFunctionName(basic::StringRef name) const noexcept;

  [[nodiscard]] static basic::StringRef getBuiltinTypeName(
      ast::BuiltinTypeKind kind) noexcept;

  [[nodiscard]] static BuiltinFunction makeBuiltinFunction(
      BuiltinFunctionKind kind);

private:
  std::vector<BuiltinEntry> Entries_;
};

} // namespace sema
} // namespace veyra

#endif // VEYRA_SEMA_BUILTINS_H