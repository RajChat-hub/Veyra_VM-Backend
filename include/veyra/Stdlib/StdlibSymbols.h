//===--- StdlibSymbols.h - Veyra Standard Library Symbol Definitions -------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public standard-library symbol declarations for the Veyra compiler
// toolchain.
// This subsystem defines stable stdlib symbol structures used to describe
// canonical module names, exported function/type/global symbols, intrinsic
// bindings, and lookup helpers in a deterministic, diagnostics-friendly form.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_STDLIB_STDLIBSYMBOLS_H
#define VEYRA_STDLIB_STDLIBSYMBOLS_H

#include "veyra/Basic/StringRef.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace stdlib {

//===----------------------------------------------------------------------===//
// Stdlib symbol kind
//===----------------------------------------------------------------------===//

enum class StdlibSymbolKind : std::uint8_t {
  Invalid = 0,
  Module,
  Type,
  Function,
  Global,
  Constant,
  IntrinsicAlias,
  Trait,
  Method
};

[[nodiscard]] const char *toString(StdlibSymbolKind kind) noexcept;

//===----------------------------------------------------------------------===//
// Stdlib module kind
//===----------------------------------------------------------------------===//

enum class StdlibModuleKind : std::uint8_t {
  Invalid = 0,
  Core,
  Sys,
  Collections,
  Math,
  IO,
  FS,
  Env,
  Prelude,
  Internal
};

[[nodiscard]] const char *toString(StdlibModuleKind kind) noexcept;

//===----------------------------------------------------------------------===//
// Stdlib visibility
//===----------------------------------------------------------------------===//

enum class StdlibVisibility : std::uint8_t {
  Invalid = 0,
  Private,
  Internal,
  Public,
  Exported
};

[[nodiscard]] const char *toString(StdlibVisibility visibility) noexcept;

//===----------------------------------------------------------------------===//
// Stdlib symbol flags
//===----------------------------------------------------------------------===//

enum class StdlibSymbolFlags : std::uint32_t {
  None = 0u,
  Builtin = 1u << 0u,
  Intrinsic = 1u << 1u,
  Generic = 1u << 2u,
  Mutable = 1u << 3u,
  CompileTimeOnly = 1u << 4u,
  RuntimeRequired = 1u << 5u,
  PreludeExport = 1u << 6u,
  Deprecated = 1u << 7u
};

[[nodiscard]] inline StdlibSymbolFlags
operator|(StdlibSymbolFlags lhs, StdlibSymbolFlags rhs) noexcept {
  return static_cast<StdlibSymbolFlags>(
      static_cast<std::uint32_t>(lhs) |
      static_cast<std::uint32_t>(rhs));
}

[[nodiscard]] inline StdlibSymbolFlags
operator&(StdlibSymbolFlags lhs, StdlibSymbolFlags rhs) noexcept {
  return static_cast<StdlibSymbolFlags>(
      static_cast<std::uint32_t>(lhs) &
      static_cast<std::uint32_t>(rhs));
}

inline StdlibSymbolFlags &operator|=(StdlibSymbolFlags &lhs,
                                     StdlibSymbolFlags rhs) noexcept {
  lhs = lhs | rhs;
  return lhs;
}

inline StdlibSymbolFlags &operator&=(StdlibSymbolFlags &lhs,
                                     StdlibSymbolFlags rhs) noexcept {
  lhs = lhs & rhs;
  return lhs;
}

[[nodiscard]] inline bool hasFlag(StdlibSymbolFlags value,
                                  StdlibSymbolFlags flag) noexcept {
  return (static_cast<std::uint32_t>(value) &
          static_cast<std::uint32_t>(flag)) != 0u;
}

//===----------------------------------------------------------------------===//
// Stdlib symbol entry
//===----------------------------------------------------------------------===//

class StdlibSymbol final {
public:
  StdlibSymbol() = default;

  explicit StdlibSymbol(StdlibSymbolKind kind) noexcept
      : Kind_(kind) {}

  StdlibSymbol(StdlibSymbolKind kind,
               basic::StringRef name)
      : Kind_(kind),
        Name_(name.str()) {}

  StdlibSymbol(StdlibSymbolKind kind,
               basic::StringRef moduleName,
               basic::StringRef name)
      : Kind_(kind),
        ModuleName_(moduleName.str()),
        Name_(name.str()) {}

  [[nodiscard]] StdlibSymbolKind getKind() const noexcept {
    return Kind_;
  }

  void setKind(StdlibSymbolKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] bool hasValidKind() const noexcept {
    return Kind_ != StdlibSymbolKind::Invalid;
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

  [[nodiscard]] basic::StringRef getMangledName() const noexcept {
    return basic::StringRef(MangledName_);
  }

  void setMangledName(basic::StringRef mangledName) {
    MangledName_ = mangledName.str();
  }

  [[nodiscard]] bool hasMangledName() const noexcept {
    return !MangledName_.empty();
  }

  [[nodiscard]] basic::StringRef getIntrinsicName() const noexcept {
    return basic::StringRef(IntrinsicName_);
  }

  void setIntrinsicName(basic::StringRef intrinsicName) {
    IntrinsicName_ = intrinsicName.str();
  }

  [[nodiscard]] bool hasIntrinsicName() const noexcept {
    return !IntrinsicName_.empty();
  }

  [[nodiscard]] StdlibVisibility getVisibility() const noexcept {
    return Visibility_;
  }

  void setVisibility(StdlibVisibility visibility) noexcept {
    Visibility_ = visibility;
  }

  [[nodiscard]] StdlibSymbolFlags getFlags() const noexcept {
    return Flags_;
  }

  void setFlags(StdlibSymbolFlags flags) noexcept {
    Flags_ = flags;
  }

  void addFlags(StdlibSymbolFlags flags) noexcept {
    Flags_ |= flags;
  }

  [[nodiscard]] bool hasFlag(StdlibSymbolFlags flag) const noexcept {
    return stdlib::hasFlag(Flags_, flag);
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Kind_ != StdlibSymbolKind::Invalid &&
           !Name_.empty() &&
           Visibility_ != StdlibVisibility::Invalid;
  }

  void clear() noexcept {
    Kind_ = StdlibSymbolKind::Invalid;
    ModuleName_.clear();
    Name_.clear();
    QualifiedName_.clear();
    TypeName_.clear();
    MangledName_.clear();
    IntrinsicName_.clear();
    Visibility_ = StdlibVisibility::Invalid;
    Flags_ = StdlibSymbolFlags::None;
  }

private:
  StdlibSymbolKind Kind_ = StdlibSymbolKind::Invalid;
  std::string ModuleName_;
  std::string Name_;
  std::string QualifiedName_;
  std::string TypeName_;
  std::string MangledName_;
  std::string IntrinsicName_;
  StdlibVisibility Visibility_ = StdlibVisibility::Public;
  StdlibSymbolFlags Flags_ = StdlibSymbolFlags::None;
};

//===----------------------------------------------------------------------===//
// Stdlib module descriptor
//===----------------------------------------------------------------------===//

class StdlibModuleDescriptor final {
public:
  StdlibModuleDescriptor() = default;

  explicit StdlibModuleDescriptor(StdlibModuleKind kind) noexcept
      : Kind_(kind) {}

  StdlibModuleDescriptor(StdlibModuleKind kind,
                         basic::StringRef name)
      : Kind_(kind),
        Name_(name.str()) {}

  [[nodiscard]] StdlibModuleKind getKind() const noexcept {
    return Kind_;
  }

  void setKind(StdlibModuleKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] bool hasValidKind() const noexcept {
    return Kind_ != StdlibModuleKind::Invalid;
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

  [[nodiscard]] basic::StringRef getSourcePath() const noexcept {
    return basic::StringRef(SourcePath_);
  }

  void setSourcePath(basic::StringRef sourcePath) {
    SourcePath_ = sourcePath.str();
  }

  [[nodiscard]] bool hasSourcePath() const noexcept {
    return !SourcePath_.empty();
  }

  [[nodiscard]] bool isPreludeModule() const noexcept {
    return PreludeModule_;
  }

  void setPreludeModule(bool value) noexcept {
    PreludeModule_ = value;
  }

  [[nodiscard]] const std::vector<StdlibSymbol> &getSymbols() const noexcept {
    return Symbols_;
  }

  [[nodiscard]] std::vector<StdlibSymbol> &getSymbols() noexcept {
    return Symbols_;
  }

  void addSymbol(const StdlibSymbol &symbol) {
    Symbols_.push_back(symbol);
  }

  void addSymbol(StdlibSymbol &&symbol) {
    Symbols_.push_back(std::move(symbol));
  }

  [[nodiscard]] std::size_t getSymbolCount() const noexcept {
    return Symbols_.size();
  }

  [[nodiscard]] bool hasSymbols() const noexcept {
    return !Symbols_.empty();
  }

  [[nodiscard]] const StdlibSymbol *getSymbol(std::size_t index) const noexcept {
    if (index >= Symbols_.size()) {
      return nullptr;
    }
    return &Symbols_[index];
  }

  [[nodiscard]] StdlibSymbol *getSymbol(std::size_t index) noexcept {
    if (index >= Symbols_.size()) {
      return nullptr;
    }
    return &Symbols_[index];
  }

  [[nodiscard]] const StdlibSymbol *findSymbol(
      basic::StringRef name) const noexcept {
    for (const StdlibSymbol &symbol : Symbols_) {
      if (symbol.getName() == name ||
          symbol.getQualifiedName() == name ||
          symbol.getMangledName() == name) {
        return &symbol;
      }
    }
    return nullptr;
  }

  [[nodiscard]] StdlibSymbol *findSymbol(
      basic::StringRef name) noexcept {
    for (StdlibSymbol &symbol : Symbols_) {
      if (symbol.getName() == name ||
          symbol.getQualifiedName() == name ||
          symbol.getMangledName() == name) {
        return &symbol;
      }
    }
    return nullptr;
  }

  void clearSymbols() noexcept {
    Symbols_.clear();
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Kind_ != StdlibModuleKind::Invalid &&
           !Name_.empty();
  }

  void clear() noexcept {
    Kind_ = StdlibModuleKind::Invalid;
    Name_.clear();
    SourcePath_.clear();
    PreludeModule_ = false;
    Symbols_.clear();
  }

private:
  StdlibModuleKind Kind_ = StdlibModuleKind::Invalid;
  std::string Name_;
  std::string SourcePath_;
  bool PreludeModule_ = false;
  std::vector<StdlibSymbol> Symbols_;
};

//===----------------------------------------------------------------------===//
// Stdlib symbol table
//===----------------------------------------------------------------------===//

class StdlibSymbolTable final {
public:
  StdlibSymbolTable() = default;

  [[nodiscard]] const std::vector<StdlibModuleDescriptor> &getModules() const
      noexcept {
    return Modules_;
  }

  [[nodiscard]] std::vector<StdlibModuleDescriptor> &getModules() noexcept {
    return Modules_;
  }

  void addModule(const StdlibModuleDescriptor &module) {
    Modules_.push_back(module);
  }

  void addModule(StdlibModuleDescriptor &&module) {
    Modules_.push_back(std::move(module));
  }

  [[nodiscard]] std::size_t getModuleCount() const noexcept {
    return Modules_.size();
  }

  [[nodiscard]] bool hasModules() const noexcept {
    return !Modules_.empty();
  }

  [[nodiscard]] const StdlibModuleDescriptor *getModule(
      std::size_t index) const noexcept {
    if (index >= Modules_.size()) {
      return nullptr;
    }
    return &Modules_[index];
  }

  [[nodiscard]] StdlibModuleDescriptor *getModule(
      std::size_t index) noexcept {
    if (index >= Modules_.size()) {
      return nullptr;
    }
    return &Modules_[index];
  }

  [[nodiscard]] const StdlibModuleDescriptor *findModule(
      basic::StringRef name) const noexcept {
    for (const StdlibModuleDescriptor &module : Modules_) {
      if (module.getName() == name) {
        return &module;
      }
    }
    return nullptr;
  }

  [[nodiscard]] StdlibModuleDescriptor *findModule(
      basic::StringRef name) noexcept {
    for (StdlibModuleDescriptor &module : Modules_) {
      if (module.getName() == name) {
        return &module;
      }
    }
    return nullptr;
  }

  [[nodiscard]] const StdlibSymbol *findSymbol(
      basic::StringRef name) const noexcept {
    for (const StdlibModuleDescriptor &module : Modules_) {
      const StdlibSymbol *symbol = module.findSymbol(name);
      if (symbol != nullptr) {
        return symbol;
      }
    }
    return nullptr;
  }

  [[nodiscard]] StdlibSymbol *findSymbol(
      basic::StringRef name) noexcept {
    for (StdlibModuleDescriptor &module : Modules_) {
      StdlibSymbol *symbol = module.findSymbol(name);
      if (symbol != nullptr) {
        return symbol;
      }
    }
    return nullptr;
  }

  [[nodiscard]] bool containsModule(basic::StringRef name) const noexcept {
    return findModule(name) != nullptr;
  }

  [[nodiscard]] bool containsSymbol(basic::StringRef name) const noexcept {
    return findSymbol(name) != nullptr;
  }

  void clear() noexcept {
    Modules_.clear();
  }

private:
  std::vector<StdlibModuleDescriptor> Modules_;
};

//===----------------------------------------------------------------------===//
// Canonical stdlib names
//===----------------------------------------------------------------------===//

struct StdlibCanonicalNames final {
  static constexpr const char *Prelude = "core.prelude";
  static constexpr const char *Option = "core.option";
  static constexpr const char *Result = "core.result";
  static constexpr const char *String = "core.string";
  static constexpr const char *Array = "core.array";
  static constexpr const char *Math = "core.math";
  static constexpr const char *SysIO = "sys.io";
  static constexpr const char *SysFS = "sys.fs";
  static constexpr const char *SysEnv = "sys.env";
  static constexpr const char *CollectionsVec = "collections.vec";
  static constexpr const char *CollectionsMap = "collections.map";
  static constexpr const char *CollectionsSet = "collections.set";
};

//===----------------------------------------------------------------------===//
// Canonical symbol builder helpers
//===----------------------------------------------------------------------===//

class StdlibSymbols final {
public:
  StdlibSymbols() = delete;

  [[nodiscard]] static StdlibSymbolTable createDefaultSymbolTable();

  [[nodiscard]] static StdlibModuleDescriptor createPreludeModule();
  [[nodiscard]] static StdlibModuleDescriptor createCoreStringModule();
  [[nodiscard]] static StdlibModuleDescriptor createCoreArrayModule();
  [[nodiscard]] static StdlibModuleDescriptor createCoreMathModule();
  [[nodiscard]] static StdlibModuleDescriptor createSysIOModule();
  [[nodiscard]] static StdlibModuleDescriptor createSysFSModule();
  [[nodiscard]] static StdlibModuleDescriptor createSysEnvModule();
  [[nodiscard]] static StdlibModuleDescriptor createCollectionsVecModule();
  [[nodiscard]] static StdlibModuleDescriptor createCollectionsMapModule();
  [[nodiscard]] static StdlibModuleDescriptor createCollectionsSetModule();
};

} // namespace stdlib
} // namespace veyra

#endif // VEYRA_STDLIB_STDLIBSYMBOLS_H