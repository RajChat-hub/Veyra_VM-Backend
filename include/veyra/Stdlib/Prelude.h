//===--- Prelude.h - Veyra Standard Prelude Declarations -------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public prelude declarations for the Veyra compiler toolchain.
// This subsystem defines stable prelude structures used to describe the
// implicitly available standard symbols, builtin aliases, core imported
// modules, default types, and semantic lookup helpers in a deterministic,
// diagnostics-friendly form.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_STDLIB_PRELUDE_H
#define VEYRA_STDLIB_PRELUDE_H

#include "veyra/Basic/StringRef.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace stdlib {

//===----------------------------------------------------------------------===//
// Prelude symbol kind
//===----------------------------------------------------------------------===//

enum class PreludeSymbolKind : std::uint8_t {
  Invalid = 0,
  Type,
  Function,
  Constant,
  Variable,
  Module,
  Alias,
  Intrinsic
};

[[nodiscard]] const char *toString(PreludeSymbolKind kind) noexcept;

//===----------------------------------------------------------------------===//
// Prelude symbol visibility
//===----------------------------------------------------------------------===//

enum class PreludeVisibility : std::uint8_t {
  Invalid = 0,
  Private,
  Internal,
  Public,
  Exported
};

[[nodiscard]] const char *toString(PreludeVisibility visibility) noexcept;

//===----------------------------------------------------------------------===//
// Prelude flags
//===----------------------------------------------------------------------===//

enum class PreludeFlags : std::uint32_t {
  None = 0u,
  Implicit = 1u << 0u,
  Builtin = 1u << 1u,
  Immutable = 1u << 2u,
  TypeAlias = 1u << 3u,
  RequiresRuntime = 1u << 4u,
  CompilerKnown = 1u << 5u,
  IntrinsicBacked = 1u << 6u
};

[[nodiscard]] inline PreludeFlags
operator|(PreludeFlags lhs, PreludeFlags rhs) noexcept {
  return static_cast<PreludeFlags>(
      static_cast<std::uint32_t>(lhs) |
      static_cast<std::uint32_t>(rhs));
}

[[nodiscard]] inline PreludeFlags
operator&(PreludeFlags lhs, PreludeFlags rhs) noexcept {
  return static_cast<PreludeFlags>(
      static_cast<std::uint32_t>(lhs) &
      static_cast<std::uint32_t>(rhs));
}

inline PreludeFlags &operator|=(PreludeFlags &lhs,
                                PreludeFlags rhs) noexcept {
  lhs = lhs | rhs;
  return lhs;
}

inline PreludeFlags &operator&=(PreludeFlags &lhs,
                                PreludeFlags rhs) noexcept {
  lhs = lhs & rhs;
  return lhs;
}

[[nodiscard]] inline bool hasFlag(PreludeFlags value,
                                  PreludeFlags flag) noexcept {
  return (static_cast<std::uint32_t>(value) &
          static_cast<std::uint32_t>(flag)) != 0u;
}

//===----------------------------------------------------------------------===//
// Prelude import
//===----------------------------------------------------------------------===//

class PreludeImport final {
public:
  PreludeImport() = default;

  explicit PreludeImport(basic::StringRef moduleName)
      : ModuleName_(moduleName.str()) {}

  PreludeImport(basic::StringRef moduleName,
                basic::StringRef alias)
      : ModuleName_(moduleName.str()),
        Alias_(alias.str()) {}

  [[nodiscard]] basic::StringRef getModuleName() const noexcept {
    return basic::StringRef(ModuleName_);
  }

  void setModuleName(basic::StringRef moduleName) {
    ModuleName_ = moduleName.str();
  }

  [[nodiscard]] bool hasModuleName() const noexcept {
    return !ModuleName_.empty();
  }

  [[nodiscard]] basic::StringRef getAlias() const noexcept {
    return basic::StringRef(Alias_);
  }

  void setAlias(basic::StringRef alias) {
    Alias_ = alias.str();
  }

  [[nodiscard]] bool hasAlias() const noexcept {
    return !Alias_.empty();
  }

  [[nodiscard]] bool implicit() const noexcept {
    return Implicit_;
  }

  void setImplicit(bool value) noexcept {
    Implicit_ = value;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return !ModuleName_.empty();
  }

  void clear() noexcept {
    ModuleName_.clear();
    Alias_.clear();
    Implicit_ = false;
  }

private:
  std::string ModuleName_;
  std::string Alias_;
  bool Implicit_ = true;
};

//===----------------------------------------------------------------------===//
// Prelude symbol
//===----------------------------------------------------------------------===//

class PreludeSymbol final {
public:
  PreludeSymbol() = default;

  explicit PreludeSymbol(PreludeSymbolKind kind) noexcept
      : Kind_(kind) {}

  PreludeSymbol(PreludeSymbolKind kind,
                basic::StringRef name)
      : Kind_(kind),
        Name_(name.str()) {}

  PreludeSymbol(PreludeSymbolKind kind,
                basic::StringRef name,
                basic::StringRef typeName)
      : Kind_(kind),
        Name_(name.str()),
        TypeName_(typeName.str()) {}

  [[nodiscard]] PreludeSymbolKind getKind() const noexcept {
    return Kind_;
  }

  void setKind(PreludeSymbolKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] bool hasValidKind() const noexcept {
    return Kind_ != PreludeSymbolKind::Invalid;
  }

  [[nodiscard]] basic::StringRef getName() const noexcept {
    return basic::StringRef(Name_);
  }

  void setName(basic::StringRef name) {
    Name_ = name.str();
  }

  [[nodiscard]] bool hasName() const noexcept {
    return !Name_.empty();
  }

  [[nodiscard]] basic::StringRef getQualifiedName() const noexcept {
    return basic::StringRef(QualifiedName_);
  }

  void setQualifiedName(basic::StringRef qualifiedName) {
    QualifiedName_ = qualifiedName.str();
  }

  [[nodiscard]] bool hasQualifiedName() const noexcept {
    return !QualifiedName_.empty();
  }

  [[nodiscard]] basic::StringRef getTypeName() const noexcept {
    return basic::StringRef(TypeName_);
  }

  void setTypeName(basic::StringRef typeName) {
    TypeName_ = typeName.str();
  }

  [[nodiscard]] bool hasTypeName() const noexcept {
    return !TypeName_.empty();
  }

  [[nodiscard]] basic::StringRef getTargetName() const noexcept {
    return basic::StringRef(TargetName_);
  }

  void setTargetName(basic::StringRef targetName) {
    TargetName_ = targetName.str();
  }

  [[nodiscard]] bool hasTargetName() const noexcept {
    return !TargetName_.empty();
  }

  [[nodiscard]] PreludeVisibility getVisibility() const noexcept {
    return Visibility_;
  }

  void setVisibility(PreludeVisibility visibility) noexcept {
    Visibility_ = visibility;
  }

  [[nodiscard]] PreludeFlags getFlags() const noexcept {
    return Flags_;
  }

  void setFlags(PreludeFlags flags) noexcept {
    Flags_ = flags;
  }

  void addFlags(PreludeFlags flags) noexcept {
    Flags_ |= flags;
  }

  [[nodiscard]] bool hasFlag(PreludeFlags flag) const noexcept {
    return stdlib::hasFlag(Flags_, flag);
  }

  [[nodiscard]] bool isBuiltin() const noexcept {
    return hasFlag(PreludeFlags::Builtin);
  }

  [[nodiscard]] bool isImplicit() const noexcept {
    return hasFlag(PreludeFlags::Implicit);
  }

  [[nodiscard]] bool isIntrinsicBacked() const noexcept {
    return hasFlag(PreludeFlags::IntrinsicBacked);
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Kind_ != PreludeSymbolKind::Invalid &&
           !Name_.empty() &&
           Visibility_ != PreludeVisibility::Invalid;
  }

  void clear() noexcept {
    Kind_ = PreludeSymbolKind::Invalid;
    Name_.clear();
    QualifiedName_.clear();
    TypeName_.clear();
    TargetName_.clear();
    Visibility_ = PreludeVisibility::Invalid;
    Flags_ = PreludeFlags::None;
  }

private:
  PreludeSymbolKind Kind_ = PreludeSymbolKind::Invalid;
  std::string Name_;
  std::string QualifiedName_;
  std::string TypeName_;
  std::string TargetName_;
  PreludeVisibility Visibility_ = PreludeVisibility::Public;
  PreludeFlags Flags_ = PreludeFlags::None;
};

//===----------------------------------------------------------------------===//
// Prelude descriptor
//===----------------------------------------------------------------------===//

class PreludeDescriptor final {
public:
  PreludeDescriptor() = default;

  explicit PreludeDescriptor(basic::StringRef name)
      : Name_(name.str()) {}

  [[nodiscard]] basic::StringRef getName() const noexcept {
    return basic::StringRef(Name_);
  }

  void setName(basic::StringRef name) {
    Name_ = name.str();
  }

  [[nodiscard]] bool hasName() const noexcept {
    return !Name_.empty();
  }

  [[nodiscard]] basic::StringRef getModuleName() const noexcept {
    return basic::StringRef(ModuleName_);
  }

  void setModuleName(basic::StringRef moduleName) {
    ModuleName_ = moduleName.str();
  }

  [[nodiscard]] bool hasModuleName() const noexcept {
    return !ModuleName_.empty();
  }

  [[nodiscard]] basic::StringRef getVersion() const noexcept {
    return basic::StringRef(Version_);
  }

  void setVersion(basic::StringRef version) {
    Version_ = version.str();
  }

  [[nodiscard]] bool hasVersion() const noexcept {
    return !Version_.empty();
  }

  [[nodiscard]] const std::vector<PreludeImport> &getImplicitImports() const
      noexcept {
    return ImplicitImports_;
  }

  [[nodiscard]] std::vector<PreludeImport> &getImplicitImports() noexcept {
    return ImplicitImports_;
  }

  void addImplicitImport(const PreludeImport &import_) {
    ImplicitImports_.push_back(import_);
  }

  void addImplicitImport(PreludeImport &&import_) {
    ImplicitImports_.push_back(std::move(import_));
  }

  [[nodiscard]] std::size_t getImplicitImportCount() const noexcept {
    return ImplicitImports_.size();
  }

  [[nodiscard]] bool hasImplicitImports() const noexcept {
    return !ImplicitImports_.empty();
  }

  void clearImplicitImports() noexcept {
    ImplicitImports_.clear();
  }

  [[nodiscard]] const std::vector<PreludeSymbol> &getSymbols() const noexcept {
    return Symbols_;
  }

  [[nodiscard]] std::vector<PreludeSymbol> &getSymbols() noexcept {
    return Symbols_;
  }

  void addSymbol(const PreludeSymbol &symbol) {
    Symbols_.push_back(symbol);
  }

  void addSymbol(PreludeSymbol &&symbol) {
    Symbols_.push_back(std::move(symbol));
  }

  [[nodiscard]] std::size_t getSymbolCount() const noexcept {
    return Symbols_.size();
  }

  [[nodiscard]] bool hasSymbols() const noexcept {
    return !Symbols_.empty();
  }

  [[nodiscard]] const PreludeSymbol *getSymbol(std::size_t index) const noexcept {
    if (index >= Symbols_.size()) {
      return nullptr;
    }
    return &Symbols_[index];
  }

  [[nodiscard]] PreludeSymbol *getSymbol(std::size_t index) noexcept {
    if (index >= Symbols_.size()) {
      return nullptr;
    }
    return &Symbols_[index];
  }

  [[nodiscard]] const PreludeSymbol *findSymbol(
      basic::StringRef name) const noexcept {
    for (const PreludeSymbol &symbol : Symbols_) {
      if (symbol.getName() == name ||
          symbol.getQualifiedName() == name) {
        return &symbol;
      }
    }
    return nullptr;
  }

  [[nodiscard]] PreludeSymbol *findSymbol(
      basic::StringRef name) noexcept {
    for (PreludeSymbol &symbol : Symbols_) {
      if (symbol.getName() == name ||
          symbol.getQualifiedName() == name) {
        return &symbol;
      }
    }
    return nullptr;
  }

  void clearSymbols() noexcept {
    Symbols_.clear();
  }

  [[nodiscard]] bool hasBuiltinType(basic::StringRef name) const noexcept {
    const PreludeSymbol *symbol = findSymbol(name);
    return symbol != nullptr &&
           symbol->getKind() == PreludeSymbolKind::Type;
  }

  [[nodiscard]] bool hasBuiltinFunction(basic::StringRef name) const noexcept {
    const PreludeSymbol *symbol = findSymbol(name);
    return symbol != nullptr &&
           (symbol->getKind() == PreludeSymbolKind::Function ||
            symbol->getKind() == PreludeSymbolKind::Intrinsic);
  }

  [[nodiscard]] bool isValid() const noexcept {
    return !Name_.empty();
  }

  void clear() noexcept {
    Name_.clear();
    ModuleName_.clear();
    Version_.clear();
    ImplicitImports_.clear();
    Symbols_.clear();
  }

private:
  std::string Name_;
  std::string ModuleName_;
  std::string Version_;
  std::vector<PreludeImport> ImplicitImports_;
  std::vector<PreludeSymbol> Symbols_;
};

//===----------------------------------------------------------------------===//
// Prelude wrapper
//===----------------------------------------------------------------------===//

class Prelude final {
public:
  Prelude() = default;

  explicit Prelude(const PreludeDescriptor &descriptor)
      : Descriptor_(descriptor) {}

  [[nodiscard]] const PreludeDescriptor &getDescriptor() const noexcept {
    return Descriptor_;
  }

  [[nodiscard]] PreludeDescriptor &getDescriptor() noexcept {
    return Descriptor_;
  }

  void setDescriptor(const PreludeDescriptor &descriptor) {
    Descriptor_ = descriptor;
  }

  void setDescriptor(PreludeDescriptor &&descriptor) {
    Descriptor_ = std::move(descriptor);
  }

  [[nodiscard]] basic::StringRef getName() const noexcept {
    return Descriptor_.getName();
  }

  [[nodiscard]] basic::StringRef getModuleName() const noexcept {
    return Descriptor_.getModuleName();
  }

  [[nodiscard]] basic::StringRef getVersion() const noexcept {
    return Descriptor_.getVersion();
  }

  [[nodiscard]] const PreludeSymbol *findSymbol(
      basic::StringRef name) const noexcept {
    return Descriptor_.findSymbol(name);
  }

  [[nodiscard]] PreludeSymbol *findSymbol(
      basic::StringRef name) noexcept {
    return Descriptor_.findSymbol(name);
  }

  [[nodiscard]] bool contains(basic::StringRef name) const noexcept {
    return findSymbol(name) != nullptr;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Descriptor_.isValid();
  }

  void clear() noexcept {
    Descriptor_.clear();
  }

  [[nodiscard]] static PreludeDescriptor createDefaultDescriptor();

private:
  PreludeDescriptor Descriptor_;
};

} // namespace stdlib
} // namespace veyra

#endif // VEYRA_STDLIB_PRELUDE_H