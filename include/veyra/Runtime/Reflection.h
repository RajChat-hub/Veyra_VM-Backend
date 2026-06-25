//===--- Reflection.h - Veyra Runtime Reflection Interfaces -----------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public reflection declarations for the Veyra compiler toolchain.
// This subsystem defines stable runtime reflection structures used to describe
// runtime type metadata, fields, functions, enum cases, module metadata, and
// lookup helpers in a deterministic, diagnostics-friendly form.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_RUNTIME_REFLECTION_H
#define VEYRA_RUNTIME_REFLECTION_H

#include "veyra/Basic/StringRef.h"
#include "veyra/Runtime/RuntimeABI.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace runtime {

//===----------------------------------------------------------------------===//
// Reflection kind
//===----------------------------------------------------------------------===//

enum class ReflectionKind : std::uint8_t {
  Invalid = 0,
  PrimitiveType,
  StructType,
  EnumType,
  FunctionType,
  Module,
  Field,
  Param,
  Function,
  Global,
  Alias
};

[[nodiscard]] const char *toString(ReflectionKind kind) noexcept;

//===----------------------------------------------------------------------===//
// Reflection visibility
//===----------------------------------------------------------------------===//

enum class ReflectionVisibility : std::uint8_t {
  Invalid = 0,
  Private,
  Internal,
  Public,
  Exported
};

[[nodiscard]] const char *toString(ReflectionVisibility visibility) noexcept;

//===----------------------------------------------------------------------===//
// Reflection flags
//===----------------------------------------------------------------------===//

enum class ReflectionFlags : std::uint32_t {
  None = 0u,
  Mutable = 1u << 0u,
  ConstexprLike = 1u << 1u,
  Extern = 1u << 2u,
  Variadic = 1u << 3u,
  Nullable = 1u << 4u,
  Builtin = 1u << 5u,
  HasPayload = 1u << 6u
};

[[nodiscard]] inline ReflectionFlags
operator|(ReflectionFlags lhs, ReflectionFlags rhs) noexcept {
  return static_cast<ReflectionFlags>(
      static_cast<std::uint32_t>(lhs) |
      static_cast<std::uint32_t>(rhs));
}

[[nodiscard]] inline ReflectionFlags
operator&(ReflectionFlags lhs, ReflectionFlags rhs) noexcept {
  return static_cast<ReflectionFlags>(
      static_cast<std::uint32_t>(lhs) &
      static_cast<std::uint32_t>(rhs));
}

inline ReflectionFlags &operator|=(ReflectionFlags &lhs,
                                   ReflectionFlags rhs) noexcept {
  lhs = lhs | rhs;
  return lhs;
}

inline ReflectionFlags &operator&=(ReflectionFlags &lhs,
                                   ReflectionFlags rhs) noexcept {
  lhs = lhs & rhs;
  return lhs;
}

[[nodiscard]] inline bool hasFlag(ReflectionFlags value,
                                  ReflectionFlags flag) noexcept {
  return (static_cast<std::uint32_t>(value) &
          static_cast<std::uint32_t>(flag)) != 0u;
}

//===----------------------------------------------------------------------===//
// Reflection field metadata
//===----------------------------------------------------------------------===//

class ReflectionField final {
public:
  ReflectionField() = default;

  ReflectionField(basic::StringRef name,
                  basic::StringRef typeName)
      : Name_(name.str()),
        TypeName_(typeName.str()) {}

  [[nodiscard]] basic::StringRef getName() const noexcept {
    return basic::StringRef(Name_);
  }

  void setName(basic::StringRef name) {
    Name_ = name.str();
  }

  [[nodiscard]] bool hasName() const noexcept {
    return !Name_.empty();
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

  [[nodiscard]] std::uint64_t getOffsetInBytes() const noexcept {
    return OffsetInBytes_;
  }

  void setOffsetInBytes(std::uint64_t value) noexcept {
    OffsetInBytes_ = value;
  }

  [[nodiscard]] std::uint64_t getSizeInBytes() const noexcept {
    return SizeInBytes_;
  }

  void setSizeInBytes(std::uint64_t value) noexcept {
    SizeInBytes_ = value;
  }

  [[nodiscard]] ReflectionVisibility getVisibility() const noexcept {
    return Visibility_;
  }

  void setVisibility(ReflectionVisibility visibility) noexcept {
    Visibility_ = visibility;
  }

  [[nodiscard]] ReflectionFlags getFlags() const noexcept {
    return Flags_;
  }

  void setFlags(ReflectionFlags flags) noexcept {
    Flags_ = flags;
  }

  void addFlags(ReflectionFlags flags) noexcept {
    Flags_ |= flags;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return !Name_.empty() &&
           !TypeName_.empty() &&
           Visibility_ != ReflectionVisibility::Invalid;
  }

  void clear() noexcept {
    Name_.clear();
    TypeName_.clear();
    OffsetInBytes_ = 0;
    SizeInBytes_ = 0;
    Visibility_ = ReflectionVisibility::Invalid;
    Flags_ = ReflectionFlags::None;
  }

private:
  std::string Name_;
  std::string TypeName_;
  std::uint64_t OffsetInBytes_ = 0;
  std::uint64_t SizeInBytes_ = 0;
  ReflectionVisibility Visibility_ = ReflectionVisibility::Public;
  ReflectionFlags Flags_ = ReflectionFlags::None;
};

//===----------------------------------------------------------------------===//
// Reflection parameter metadata
//===----------------------------------------------------------------------===//

class ReflectionParam final {
public:
  ReflectionParam() = default;

  ReflectionParam(basic::StringRef name,
                  basic::StringRef typeName)
      : Name_(name.str()),
        TypeName_(typeName.str()) {}

  [[nodiscard]] basic::StringRef getName() const noexcept {
    return basic::StringRef(Name_);
  }

  void setName(basic::StringRef name) {
    Name_ = name.str();
  }

  [[nodiscard]] bool hasName() const noexcept {
    return !Name_.empty();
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

  [[nodiscard]] std::uint32_t getIndex() const noexcept {
    return Index_;
  }

  void setIndex(std::uint32_t value) noexcept {
    Index_ = value;
  }

  [[nodiscard]] ReflectionFlags getFlags() const noexcept {
    return Flags_;
  }

  void setFlags(ReflectionFlags flags) noexcept {
    Flags_ = flags;
  }

  void addFlags(ReflectionFlags flags) noexcept {
    Flags_ |= flags;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return !TypeName_.empty();
  }

  void clear() noexcept {
    Name_.clear();
    TypeName_.clear();
    Index_ = 0;
    Flags_ = ReflectionFlags::None;
  }

private:
  std::string Name_;
  std::string TypeName_;
  std::uint32_t Index_ = 0;
  ReflectionFlags Flags_ = ReflectionFlags::None;
};

//===----------------------------------------------------------------------===//
// Reflection enum case metadata
//===----------------------------------------------------------------------===//

class ReflectionEnumCase final {
public:
  ReflectionEnumCase() = default;

  explicit ReflectionEnumCase(basic::StringRef name)
      : Name_(name.str()) {}

  ReflectionEnumCase(basic::StringRef name,
                     std::int64_t value) noexcept
      : Name_(name.str()),
        Value_(value) {}

  [[nodiscard]] basic::StringRef getName() const noexcept {
    return basic::StringRef(Name_);
  }

  void setName(basic::StringRef name) {
    Name_ = name.str();
  }

  [[nodiscard]] bool hasName() const noexcept {
    return !Name_.empty();
  }

  [[nodiscard]] std::int64_t getValue() const noexcept {
    return Value_;
  }

  void setValue(std::int64_t value) noexcept {
    Value_ = value;
  }

  [[nodiscard]] bool hasPayloadType() const noexcept {
    return !PayloadTypeName_.empty();
  }

  [[nodiscard]] basic::StringRef getPayloadTypeName() const noexcept {
    return basic::StringRef(PayloadTypeName_);
  }

  void setPayloadTypeName(basic::StringRef typeName) {
    PayloadTypeName_ = typeName.str();
  }

  [[nodiscard]] bool isValid() const noexcept {
    return !Name_.empty();
  }

  void clear() noexcept {
    Name_.clear();
    Value_ = 0;
    PayloadTypeName_.clear();
  }

private:
  std::string Name_;
  std::int64_t Value_ = 0;
  std::string PayloadTypeName_;
};

//===----------------------------------------------------------------------===//
// Reflection function metadata
//===----------------------------------------------------------------------===//

class ReflectionFunction final {
public:
  ReflectionFunction() = default;

  explicit ReflectionFunction(basic::StringRef name)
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

  [[nodiscard]] basic::StringRef getMangledName() const noexcept {
    return basic::StringRef(MangledName_);
  }

  void setMangledName(basic::StringRef name) {
    MangledName_ = name.str();
  }

  [[nodiscard]] bool hasMangledName() const noexcept {
    return !MangledName_.empty();
  }

  [[nodiscard]] basic::StringRef getReturnTypeName() const noexcept {
    return basic::StringRef(ReturnTypeName_);
  }

  void setReturnTypeName(basic::StringRef typeName) {
    ReturnTypeName_ = typeName.str();
  }

  [[nodiscard]] bool hasReturnTypeName() const noexcept {
    return !ReturnTypeName_.empty();
  }

  [[nodiscard]] const std::vector<ReflectionParam> &getParams() const noexcept {
    return Params_;
  }

  [[nodiscard]] std::vector<ReflectionParam> &getParams() noexcept {
    return Params_;
  }

  void addParam(const ReflectionParam &param) {
    Params_.push_back(param);
  }

  void addParam(ReflectionParam &&param) {
    Params_.push_back(std::move(param));
  }

  [[nodiscard]] std::size_t getParamCount() const noexcept {
    return Params_.size();
  }

  [[nodiscard]] bool hasParams() const noexcept {
    return !Params_.empty();
  }

  [[nodiscard]] const ReflectionParam *getParam(std::size_t index) const noexcept {
    if (index >= Params_.size()) {
      return nullptr;
    }
    return &Params_[index];
  }

  [[nodiscard]] ReflectionParam *getParam(std::size_t index) noexcept {
    if (index >= Params_.size()) {
      return nullptr;
    }
    return &Params_[index];
  }

  void clearParams() noexcept {
    Params_.clear();
  }

  [[nodiscard]] ReflectionVisibility getVisibility() const noexcept {
    return Visibility_;
  }

  void setVisibility(ReflectionVisibility visibility) noexcept {
    Visibility_ = visibility;
  }

  [[nodiscard]] RuntimeCallingConvention getCallingConvention() const noexcept {
    return CallingConvention_;
  }

  void setCallingConvention(RuntimeCallingConvention cc) noexcept {
    CallingConvention_ = cc;
  }

  [[nodiscard]] ReflectionFlags getFlags() const noexcept {
    return Flags_;
  }

  void setFlags(ReflectionFlags flags) noexcept {
    Flags_ = flags;
  }

  void addFlags(ReflectionFlags flags) noexcept {
    Flags_ |= flags;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return !Name_.empty() &&
           !ReturnTypeName_.empty() &&
           Visibility_ != ReflectionVisibility::Invalid &&
           CallingConvention_ != RuntimeCallingConvention::Invalid;
  }

  void clear() noexcept {
    Name_.clear();
    MangledName_.clear();
    ReturnTypeName_.clear();
    Params_.clear();
    Visibility_ = ReflectionVisibility::Invalid;
    CallingConvention_ = RuntimeCallingConvention::Invalid;
    Flags_ = ReflectionFlags::None;
  }

private:
  std::string Name_;
  std::string MangledName_;
  std::string ReturnTypeName_;
  std::vector<ReflectionParam> Params_;
  ReflectionVisibility Visibility_ = ReflectionVisibility::Public;
  RuntimeCallingConvention CallingConvention_ =
      RuntimeCallingConvention::C;
  ReflectionFlags Flags_ = ReflectionFlags::None;
};

//===----------------------------------------------------------------------===//
// Reflection type metadata
//===----------------------------------------------------------------------===//

class ReflectionType final {
public:
  ReflectionType() = default;

  explicit ReflectionType(ReflectionKind kind) noexcept
      : Kind_(kind) {}

  ReflectionType(ReflectionKind kind,
                 basic::StringRef name)
      : Kind_(kind),
        Name_(name.str()) {}

  [[nodiscard]] ReflectionKind getKind() const noexcept {
    return Kind_;
  }

  void setKind(ReflectionKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] bool hasValidKind() const noexcept {
    return Kind_ != ReflectionKind::Invalid;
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

  void setQualifiedName(basic::StringRef name) {
    QualifiedName_ = name.str();
  }

  [[nodiscard]] bool hasQualifiedName() const noexcept {
    return !QualifiedName_.empty();
  }

  [[nodiscard]] std::uint64_t getSizeInBytes() const noexcept {
    return SizeInBytes_;
  }

  void setSizeInBytes(std::uint64_t value) noexcept {
    SizeInBytes_ = value;
  }

  [[nodiscard]] std::uint64_t getAlignmentInBytes() const noexcept {
    return AlignmentInBytes_;
  }

  void setAlignmentInBytes(std::uint64_t value) noexcept {
    AlignmentInBytes_ = value;
  }

  [[nodiscard]] ReflectionVisibility getVisibility() const noexcept {
    return Visibility_;
  }

  void setVisibility(ReflectionVisibility visibility) noexcept {
    Visibility_ = visibility;
  }

  [[nodiscard]] ReflectionFlags getFlags() const noexcept {
    return Flags_;
  }

  void setFlags(ReflectionFlags flags) noexcept {
    Flags_ = flags;
  }

  void addFlags(ReflectionFlags flags) noexcept {
    Flags_ |= flags;
  }

  [[nodiscard]] basic::StringRef getUnderlyingTypeName() const noexcept {
    return basic::StringRef(UnderlyingTypeName_);
  }

  void setUnderlyingTypeName(basic::StringRef name) {
    UnderlyingTypeName_ = name.str();
  }

  [[nodiscard]] bool hasUnderlyingTypeName() const noexcept {
    return !UnderlyingTypeName_.empty();
  }

  [[nodiscard]] const std::vector<ReflectionField> &getFields() const noexcept {
    return Fields_;
  }

  [[nodiscard]] std::vector<ReflectionField> &getFields() noexcept {
    return Fields_;
  }

  void addField(const ReflectionField &field) {
    Fields_.push_back(field);
  }

  void addField(ReflectionField &&field) {
    Fields_.push_back(std::move(field));
  }

  [[nodiscard]] std::size_t getFieldCount() const noexcept {
    return Fields_.size();
  }

  [[nodiscard]] bool hasFields() const noexcept {
    return !Fields_.empty();
  }

  [[nodiscard]] const ReflectionField *getField(std::size_t index) const noexcept {
    if (index >= Fields_.size()) {
      return nullptr;
    }
    return &Fields_[index];
  }

  [[nodiscard]] ReflectionField *getField(std::size_t index) noexcept {
    if (index >= Fields_.size()) {
      return nullptr;
    }
    return &Fields_[index];
  }

  void clearFields() noexcept {
    Fields_.clear();
  }

  [[nodiscard]] const std::vector<ReflectionEnumCase> &getEnumCases() const noexcept {
    return EnumCases_;
  }

  [[nodiscard]] std::vector<ReflectionEnumCase> &getEnumCases() noexcept {
    return EnumCases_;
  }

  void addEnumCase(const ReflectionEnumCase &enumCase) {
    EnumCases_.push_back(enumCase);
  }

  void addEnumCase(ReflectionEnumCase &&enumCase) {
    EnumCases_.push_back(std::move(enumCase));
  }

  [[nodiscard]] std::size_t getEnumCaseCount() const noexcept {
    return EnumCases_.size();
  }

  [[nodiscard]] bool hasEnumCases() const noexcept {
    return !EnumCases_.empty();
  }

  [[nodiscard]] const ReflectionEnumCase *getEnumCase(std::size_t index) const noexcept {
    if (index >= EnumCases_.size()) {
      return nullptr;
    }
    return &EnumCases_[index];
  }

  [[nodiscard]] ReflectionEnumCase *getEnumCase(std::size_t index) noexcept {
    if (index >= EnumCases_.size()) {
      return nullptr;
    }
    return &EnumCases_[index];
  }

  void clearEnumCases() noexcept {
    EnumCases_.clear();
  }

  [[nodiscard]] const std::vector<ReflectionFunction> &getMethods() const noexcept {
    return Methods_;
  }

  [[nodiscard]] std::vector<ReflectionFunction> &getMethods() noexcept {
    return Methods_;
  }

  void addMethod(const ReflectionFunction &method) {
    Methods_.push_back(method);
  }

  void addMethod(ReflectionFunction &&method) {
    Methods_.push_back(std::move(method));
  }

  [[nodiscard]] std::size_t getMethodCount() const noexcept {
    return Methods_.size();
  }

  [[nodiscard]] bool hasMethods() const noexcept {
    return !Methods_.empty();
  }

  [[nodiscard]] const ReflectionFunction *getMethod(std::size_t index) const noexcept {
    if (index >= Methods_.size()) {
      return nullptr;
    }
    return &Methods_[index];
  }

  [[nodiscard]] ReflectionFunction *getMethod(std::size_t index) noexcept {
    if (index >= Methods_.size()) {
      return nullptr;
    }
    return &Methods_[index];
  }

  void clearMethods() noexcept {
    Methods_.clear();
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Kind_ != ReflectionKind::Invalid &&
           !Name_.empty() &&
           Visibility_ != ReflectionVisibility::Invalid;
  }

  void clear() noexcept {
    Kind_ = ReflectionKind::Invalid;
    Name_.clear();
    QualifiedName_.clear();
    SizeInBytes_ = 0;
    AlignmentInBytes_ = 0;
    Visibility_ = ReflectionVisibility::Invalid;
    Flags_ = ReflectionFlags::None;
    UnderlyingTypeName_.clear();
    Fields_.clear();
    EnumCases_.clear();
    Methods_.clear();
  }

private:
  ReflectionKind Kind_ = ReflectionKind::Invalid;
  std::string Name_;
  std::string QualifiedName_;
  std::uint64_t SizeInBytes_ = 0;
  std::uint64_t AlignmentInBytes_ = 0;
  ReflectionVisibility Visibility_ = ReflectionVisibility::Public;
  ReflectionFlags Flags_ = ReflectionFlags::None;
  std::string UnderlyingTypeName_;
  std::vector<ReflectionField> Fields_;
  std::vector<ReflectionEnumCase> EnumCases_;
  std::vector<ReflectionFunction> Methods_;
};

//===----------------------------------------------------------------------===//
// Reflection module metadata
//===----------------------------------------------------------------------===//

class ReflectionModule final {
public:
  ReflectionModule() = default;

  explicit ReflectionModule(basic::StringRef name)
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

  [[nodiscard]] basic::StringRef getSourcePath() const noexcept {
    return basic::StringRef(SourcePath_);
  }

  void setSourcePath(basic::StringRef path) {
    SourcePath_ = path.str();
  }

  [[nodiscard]] bool hasSourcePath() const noexcept {
    return !SourcePath_.empty();
  }

  [[nodiscard]] basic::StringRef getTargetTriple() const noexcept {
    return basic::StringRef(TargetTriple_);
  }

  void setTargetTriple(basic::StringRef triple) {
    TargetTriple_ = triple.str();
  }

  [[nodiscard]] bool hasTargetTriple() const noexcept {
    return !TargetTriple_.empty();
  }

  [[nodiscard]] const std::vector<ReflectionType> &getTypes() const noexcept {
    return Types_;
  }

  [[nodiscard]] std::vector<ReflectionType> &getTypes() noexcept {
    return Types_;
  }

  void addType(const ReflectionType &type) {
    Types_.push_back(type);
  }

  void addType(ReflectionType &&type) {
    Types_.push_back(std::move(type));
  }

  [[nodiscard]] std::size_t getTypeCount() const noexcept {
    return Types_.size();
  }

  [[nodiscard]] bool hasTypes() const noexcept {
    return !Types_.empty();
  }

  [[nodiscard]] const ReflectionType *findType(basic::StringRef name) const noexcept {
    for (const ReflectionType &type : Types_) {
      if (type.getName() == name || type.getQualifiedName() == name) {
        return &type;
      }
    }
    return nullptr;
  }

  [[nodiscard]] ReflectionType *findType(basic::StringRef name) noexcept {
    for (ReflectionType &type : Types_) {
      if (type.getName() == name || type.getQualifiedName() == name) {
        return &type;
      }
    }
    return nullptr;
  }

  void clearTypes() noexcept {
    Types_.clear();
  }

  [[nodiscard]] const std::vector<ReflectionFunction> &getFunctions() const noexcept {
    return Functions_;
  }

  [[nodiscard]] std::vector<ReflectionFunction> &getFunctions() noexcept {
    return Functions_;
  }

  void addFunction(const ReflectionFunction &function) {
    Functions_.push_back(function);
  }

  void addFunction(ReflectionFunction &&function) {
    Functions_.push_back(std::move(function));
  }

  [[nodiscard]] std::size_t getFunctionCount() const noexcept {
    return Functions_.size();
  }

  [[nodiscard]] bool hasFunctions() const noexcept {
    return !Functions_.empty();
  }

  [[nodiscard]] const ReflectionFunction *findFunction(
      basic::StringRef name) const noexcept {
    for (const ReflectionFunction &function : Functions_) {
      if (function.getName() == name ||
          function.getMangledName() == name) {
        return &function;
      }
    }
    return nullptr;
  }

  [[nodiscard]] ReflectionFunction *findFunction(
      basic::StringRef name) noexcept {
    for (ReflectionFunction &function : Functions_) {
      if (function.getName() == name ||
          function.getMangledName() == name) {
        return &function;
      }
    }
    return nullptr;
  }

  void clearFunctions() noexcept {
    Functions_.clear();
  }

  [[nodiscard]] bool isValid() const noexcept {
    return !Name_.empty();
  }

  void clear() noexcept {
    Name_.clear();
    SourcePath_.clear();
    TargetTriple_.clear();
    Types_.clear();
    Functions_.clear();
  }

private:
  std::string Name_;
  std::string SourcePath_;
  std::string TargetTriple_;
  std::vector<ReflectionType> Types_;
  std::vector<ReflectionFunction> Functions_;
};

//===----------------------------------------------------------------------===//
// Reflection registry
//===----------------------------------------------------------------------===//

class ReflectionRegistry final {
public:
  ReflectionRegistry() = default;

  [[nodiscard]] const std::vector<ReflectionModule> &getModules() const noexcept {
    return Modules_;
  }

  [[nodiscard]] std::vector<ReflectionModule> &getModules() noexcept {
    return Modules_;
  }

  void addModule(const ReflectionModule &module) {
    Modules_.push_back(module);
  }

  void addModule(ReflectionModule &&module) {
    Modules_.push_back(std::move(module));
  }

  [[nodiscard]] std::size_t getModuleCount() const noexcept {
    return Modules_.size();
  }

  [[nodiscard]] bool hasModules() const noexcept {
    return !Modules_.empty();
  }

  [[nodiscard]] const ReflectionModule *findModule(
      basic::StringRef name) const noexcept {
    for (const ReflectionModule &module : Modules_) {
      if (module.getName() == name) {
        return &module;
      }
    }
    return nullptr;
  }

  [[nodiscard]] ReflectionModule *findModule(
      basic::StringRef name) noexcept {
    for (ReflectionModule &module : Modules_) {
      if (module.getName() == name) {
        return &module;
      }
    }
    return nullptr;
  }

  [[nodiscard]] const ReflectionType *findType(
      basic::StringRef qualifiedName) const noexcept {
    for (const ReflectionModule &module : Modules_) {
      const ReflectionType *type = module.findType(qualifiedName);
      if (type != nullptr) {
        return type;
      }
    }
    return nullptr;
  }

  [[nodiscard]] ReflectionType *findType(
      basic::StringRef qualifiedName) noexcept {
    for (ReflectionModule &module : Modules_) {
      ReflectionType *type = module.findType(qualifiedName);
      if (type != nullptr) {
        return type;
      }
    }
    return nullptr;
  }

  [[nodiscard]] const ReflectionFunction *findFunction(
      basic::StringRef name) const noexcept {
    for (const ReflectionModule &module : Modules_) {
      const ReflectionFunction *function = module.findFunction(name);
      if (function != nullptr) {
        return function;
      }
    }
    return nullptr;
  }

  [[nodiscard]] ReflectionFunction *findFunction(
      basic::StringRef name) noexcept {
    for (ReflectionModule &module : Modules_) {
      ReflectionFunction *function = module.findFunction(name);
      if (function != nullptr) {
        return function;
      }
    }
    return nullptr;
  }

  void clear() noexcept {
    Modules_.clear();
  }

private:
  std::vector<ReflectionModule> Modules_;
};

} // namespace runtime
} // namespace veyra

#endif // VEYRA_RUNTIME_REFLECTION_H