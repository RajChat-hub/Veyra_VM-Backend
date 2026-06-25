//===--- RuntimeABI.h - Veyra Runtime ABI Contracts ------------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public runtime-ABI declarations for the Veyra compiler toolchain.
// This subsystem defines stable runtime ABI structures used to describe
// calling conventions, exported runtime entry points, value-layout rules,
// string/slice ABI shapes, and low-level runtime interoperability metadata in
// a deterministic, diagnostics-friendly form.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_RUNTIME_RUNTIMEABI_H
#define VEYRA_RUNTIME_RUNTIMEABI_H

#include "veyra/Basic/StringRef.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace runtime {

//===----------------------------------------------------------------------===//
// Runtime ABI kind
//===----------------------------------------------------------------------===//

enum class RuntimeABIKind : std::uint8_t {
  Invalid = 0,
  Native,
  ItaniumLike,
  MSVC,
  StableVeyraV1
};

[[nodiscard]] const char *toString(RuntimeABIKind kind) noexcept;

//===----------------------------------------------------------------------===//
// Runtime calling convention
//===----------------------------------------------------------------------===//

enum class RuntimeCallingConvention : std::uint8_t {
  Invalid = 0,
  C,
  Fast,
  Cold,
  System,
  Veyra
};

[[nodiscard]] const char *toString(RuntimeCallingConvention cc) noexcept;

//===----------------------------------------------------------------------===//
// Runtime value category
//===----------------------------------------------------------------------===//

enum class RuntimeValueCategory : std::uint8_t {
  Invalid = 0,
  Void,
  Integer,
  Float,
  Pointer,
  Aggregate,
  String,
  Slice,
  Function,
  Opaque
};

[[nodiscard]] const char *toString(RuntimeValueCategory category) noexcept;

//===----------------------------------------------------------------------===//
// Runtime linkage kind
//===----------------------------------------------------------------------===//

enum class RuntimeLinkageKind : std::uint8_t {
  Invalid = 0,
  External,
  Internal,
  Weak,
  Exported
};

[[nodiscard]] const char *toString(RuntimeLinkageKind kind) noexcept;

//===----------------------------------------------------------------------===//
// Runtime symbol flags
//===----------------------------------------------------------------------===//

enum class RuntimeSymbolFlags : std::uint32_t {
  None = 0u,
  NoReturn = 1u << 0u,
  Pure = 1u << 1u,
  ConstExprLike = 1u << 2u,
  Allocator = 1u << 3u,
  Deallocator = 1u << 4u,
  ThreadSafe = 1u << 5u,
  PanicEntry = 1u << 6u
};

[[nodiscard]] inline RuntimeSymbolFlags
operator|(RuntimeSymbolFlags lhs, RuntimeSymbolFlags rhs) noexcept {
  return static_cast<RuntimeSymbolFlags>(
      static_cast<std::uint32_t>(lhs) |
      static_cast<std::uint32_t>(rhs));
}

[[nodiscard]] inline RuntimeSymbolFlags
operator&(RuntimeSymbolFlags lhs, RuntimeSymbolFlags rhs) noexcept {
  return static_cast<RuntimeSymbolFlags>(
      static_cast<std::uint32_t>(lhs) &
      static_cast<std::uint32_t>(rhs));
}

inline RuntimeSymbolFlags &operator|=(RuntimeSymbolFlags &lhs,
                                      RuntimeSymbolFlags rhs) noexcept {
  lhs = lhs | rhs;
  return lhs;
}

inline RuntimeSymbolFlags &operator&=(RuntimeSymbolFlags &lhs,
                                      RuntimeSymbolFlags rhs) noexcept {
  lhs = lhs & rhs;
  return lhs;
}

[[nodiscard]] inline bool hasFlag(RuntimeSymbolFlags value,
                                  RuntimeSymbolFlags flag) noexcept {
  return (static_cast<std::uint32_t>(value) &
          static_cast<std::uint32_t>(flag)) != 0u;
}

//===----------------------------------------------------------------------===//
// Runtime type layout
//===----------------------------------------------------------------------===//

class RuntimeTypeLayout final {
public:
  RuntimeTypeLayout() = default;

  explicit RuntimeTypeLayout(RuntimeValueCategory category) noexcept
      : Category_(category) {}

  RuntimeTypeLayout(RuntimeValueCategory category,
                    std::uint64_t sizeInBytes,
                    std::uint64_t alignmentInBytes) noexcept
      : Category_(category),
        SizeInBytes_(sizeInBytes),
        AlignmentInBytes_(alignmentInBytes) {}

  [[nodiscard]] RuntimeValueCategory getCategory() const noexcept {
    return Category_;
  }

  void setCategory(RuntimeValueCategory category) noexcept {
    Category_ = category;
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

  [[nodiscard]] bool passedIndirectly() const noexcept {
    return PassedIndirectly_;
  }

  void setPassedIndirectly(bool value) noexcept {
    PassedIndirectly_ = value;
  }

  [[nodiscard]] bool returnedIndirectly() const noexcept {
    return ReturnedIndirectly_;
  }

  void setReturnedIndirectly(bool value) noexcept {
    ReturnedIndirectly_ = value;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Category_ != RuntimeValueCategory::Invalid;
  }

  void clear() noexcept {
    Category_ = RuntimeValueCategory::Invalid;
    SizeInBytes_ = 0;
    AlignmentInBytes_ = 0;
    PassedIndirectly_ = false;
    ReturnedIndirectly_ = false;
  }

private:
  RuntimeValueCategory Category_ = RuntimeValueCategory::Invalid;
  std::uint64_t SizeInBytes_ = 0;
  std::uint64_t AlignmentInBytes_ = 0;
  bool PassedIndirectly_ = false;
  bool ReturnedIndirectly_ = false;
};

//===----------------------------------------------------------------------===//
// Runtime parameter ABI
//===----------------------------------------------------------------------===//

class RuntimeParamABI final {
public:
  RuntimeParamABI() = default;

  explicit RuntimeParamABI(basic::StringRef name)
      : Name_(name.str()) {}

  RuntimeParamABI(basic::StringRef name,
                  const RuntimeTypeLayout &layout)
      : Name_(name.str()),
        Layout_(layout) {}

  [[nodiscard]] basic::StringRef getName() const noexcept {
    return basic::StringRef(Name_);
  }

  void setName(basic::StringRef name) {
    Name_ = name.str();
  }

  [[nodiscard]] bool hasName() const noexcept {
    return !Name_.empty();
  }

  [[nodiscard]] const RuntimeTypeLayout &getLayout() const noexcept {
    return Layout_;
  }

  [[nodiscard]] RuntimeTypeLayout &getLayout() noexcept {
    return Layout_;
  }

  void setLayout(const RuntimeTypeLayout &layout) {
    Layout_ = layout;
  }

  [[nodiscard]] bool isSRet() const noexcept {
    return IsSRet_;
  }

  void setSRet(bool value) noexcept {
    IsSRet_ = value;
  }

  [[nodiscard]] bool isByVal() const noexcept {
    return IsByVal_;
  }

  void setByVal(bool value) noexcept {
    IsByVal_ = value;
  }

  [[nodiscard]] bool isNoAlias() const noexcept {
    return IsNoAlias_;
  }

  void setNoAlias(bool value) noexcept {
    IsNoAlias_ = value;
  }

  [[nodiscard]] bool isNonNull() const noexcept {
    return IsNonNull_;
  }

  void setNonNull(bool value) noexcept {
    IsNonNull_ = value;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Layout_.isValid();
  }

  void clear() noexcept {
    Name_.clear();
    Layout_.clear();
    IsSRet_ = false;
    IsByVal_ = false;
    IsNoAlias_ = false;
    IsNonNull_ = false;
  }

private:
  std::string Name_;
  RuntimeTypeLayout Layout_;
  bool IsSRet_ = false;
  bool IsByVal_ = false;
  bool IsNoAlias_ = false;
  bool IsNonNull_ = false;
};

//===----------------------------------------------------------------------===//
// Runtime function ABI
//===----------------------------------------------------------------------===//

class RuntimeFunctionABI final {
public:
  RuntimeFunctionABI() = default;

  explicit RuntimeFunctionABI(basic::StringRef name)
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

  [[nodiscard]] RuntimeCallingConvention getCallingConvention() const noexcept {
    return CallingConvention_;
  }

  void setCallingConvention(RuntimeCallingConvention cc) noexcept {
    CallingConvention_ = cc;
  }

  [[nodiscard]] RuntimeLinkageKind getLinkageKind() const noexcept {
    return Linkage_;
  }

  void setLinkageKind(RuntimeLinkageKind linkage) noexcept {
    Linkage_ = linkage;
  }

  [[nodiscard]] const RuntimeTypeLayout &getReturnLayout() const noexcept {
    return ReturnLayout_;
  }

  [[nodiscard]] RuntimeTypeLayout &getReturnLayout() noexcept {
    return ReturnLayout_;
  }

  void setReturnLayout(const RuntimeTypeLayout &layout) {
    ReturnLayout_ = layout;
  }

  [[nodiscard]] const std::vector<RuntimeParamABI> &getParams() const noexcept {
    return Params_;
  }

  [[nodiscard]] std::vector<RuntimeParamABI> &getParams() noexcept {
    return Params_;
  }

  void addParam(const RuntimeParamABI &param) {
    Params_.push_back(param);
  }

  void addParam(RuntimeParamABI &&param) {
    Params_.push_back(std::move(param));
  }

  [[nodiscard]] std::size_t getParamCount() const noexcept {
    return Params_.size();
  }

  [[nodiscard]] bool hasParams() const noexcept {
    return !Params_.empty();
  }

  [[nodiscard]] const RuntimeParamABI *getParam(std::size_t index) const noexcept {
    if (index >= Params_.size()) {
      return nullptr;
    }
    return &Params_[index];
  }

  [[nodiscard]] RuntimeParamABI *getParam(std::size_t index) noexcept {
    if (index >= Params_.size()) {
      return nullptr;
    }
    return &Params_[index];
  }

  void clearParams() noexcept {
    Params_.clear();
  }

  [[nodiscard]] bool isVariadic() const noexcept {
    return Variadic_;
  }

  void setVariadic(bool value) noexcept {
    Variadic_ = value;
  }

  [[nodiscard]] RuntimeSymbolFlags getFlags() const noexcept {
    return Flags_;
  }

  void setFlags(RuntimeSymbolFlags flags) noexcept {
    Flags_ = flags;
  }

  void addFlags(RuntimeSymbolFlags flags) noexcept {
    Flags_ |= flags;
  }

  [[nodiscard]] bool hasFlag(RuntimeSymbolFlags flag) const noexcept {
    return runtime::hasFlag(Flags_, flag);
  }

  [[nodiscard]] bool isValid() const noexcept {
    return !Name_.empty() &&
           CallingConvention_ != RuntimeCallingConvention::Invalid &&
           Linkage_ != RuntimeLinkageKind::Invalid &&
           ReturnLayout_.isValid();
  }

  void clear() noexcept {
    Name_.clear();
    CallingConvention_ = RuntimeCallingConvention::Invalid;
    Linkage_ = RuntimeLinkageKind::Invalid;
    ReturnLayout_.clear();
    Params_.clear();
    Variadic_ = false;
    Flags_ = RuntimeSymbolFlags::None;
  }

private:
  std::string Name_;
  RuntimeCallingConvention CallingConvention_ =
      RuntimeCallingConvention::C;
  RuntimeLinkageKind Linkage_ = RuntimeLinkageKind::External;
  RuntimeTypeLayout ReturnLayout_;
  std::vector<RuntimeParamABI> Params_;
  bool Variadic_ = false;
  RuntimeSymbolFlags Flags_ = RuntimeSymbolFlags::None;
};

//===----------------------------------------------------------------------===//
// Runtime string ABI
//===----------------------------------------------------------------------===//

class RuntimeStringABI final {
public:
  RuntimeStringABI() = default;

  [[nodiscard]] std::uint64_t getDataOffset() const noexcept {
    return DataOffset_;
  }

  void setDataOffset(std::uint64_t value) noexcept {
    DataOffset_ = value;
  }

  [[nodiscard]] std::uint64_t getSizeOffset() const noexcept {
    return SizeOffset_;
  }

  void setSizeOffset(std::uint64_t value) noexcept {
    SizeOffset_ = value;
  }

  [[nodiscard]] std::uint64_t getTotalSizeInBytes() const noexcept {
    return TotalSizeInBytes_;
  }

  void setTotalSizeInBytes(std::uint64_t value) noexcept {
    TotalSizeInBytes_ = value;
  }

  [[nodiscard]] std::uint64_t getAlignmentInBytes() const noexcept {
    return AlignmentInBytes_;
  }

  void setAlignmentInBytes(std::uint64_t value) noexcept {
    AlignmentInBytes_ = value;
  }

  [[nodiscard]] bool nullTerminatedView() const noexcept {
    return NullTerminatedView_;
  }

  void setNullTerminatedView(bool value) noexcept {
    NullTerminatedView_ = value;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return TotalSizeInBytes_ != 0 && AlignmentInBytes_ != 0;
  }

  void clear() noexcept {
    DataOffset_ = 0;
    SizeOffset_ = 0;
    TotalSizeInBytes_ = 0;
    AlignmentInBytes_ = 0;
    NullTerminatedView_ = false;
  }

private:
  std::uint64_t DataOffset_ = 0;
  std::uint64_t SizeOffset_ = sizeof(void *);
  std::uint64_t TotalSizeInBytes_ = sizeof(void *) + sizeof(std::uint64_t);
  std::uint64_t AlignmentInBytes_ = alignof(void *);
  bool NullTerminatedView_ = false;
};

//===----------------------------------------------------------------------===//
// Runtime slice ABI
//===----------------------------------------------------------------------===//

class RuntimeSliceABI final {
public:
  RuntimeSliceABI() = default;

  [[nodiscard]] std::uint64_t getDataOffset() const noexcept {
    return DataOffset_;
  }

  void setDataOffset(std::uint64_t value) noexcept {
    DataOffset_ = value;
  }

  [[nodiscard]] std::uint64_t getSizeOffset() const noexcept {
    return SizeOffset_;
  }

  void setSizeOffset(std::uint64_t value) noexcept {
    SizeOffset_ = value;
  }

  [[nodiscard]] std::uint64_t getCapacityOffset() const noexcept {
    return CapacityOffset_;
  }

  void setCapacityOffset(std::uint64_t value) noexcept {
    CapacityOffset_ = value;
  }

  [[nodiscard]] std::uint64_t getTotalSizeInBytes() const noexcept {
    return TotalSizeInBytes_;
  }

  void setTotalSizeInBytes(std::uint64_t value) noexcept {
    TotalSizeInBytes_ = value;
  }

  [[nodiscard]] std::uint64_t getAlignmentInBytes() const noexcept {
    return AlignmentInBytes_;
  }

  void setAlignmentInBytes(std::uint64_t value) noexcept {
    AlignmentInBytes_ = value;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return TotalSizeInBytes_ != 0 && AlignmentInBytes_ != 0;
  }

  void clear() noexcept {
    DataOffset_ = 0;
    SizeOffset_ = sizeof(void *);
    CapacityOffset_ = sizeof(void *) + sizeof(std::uint64_t);
    TotalSizeInBytes_ =
        sizeof(void *) + sizeof(std::uint64_t) + sizeof(std::uint64_t);
    AlignmentInBytes_ = alignof(void *);
  }

private:
  std::uint64_t DataOffset_ = 0;
  std::uint64_t SizeOffset_ = sizeof(void *);
  std::uint64_t CapacityOffset_ = sizeof(void *) + sizeof(std::uint64_t);
  std::uint64_t TotalSizeInBytes_ =
      sizeof(void *) + sizeof(std::uint64_t) + sizeof(std::uint64_t);
  std::uint64_t AlignmentInBytes_ = alignof(void *);
};

//===----------------------------------------------------------------------===//
// Runtime ABI descriptor
//===----------------------------------------------------------------------===//

class RuntimeABIDescriptor final {
public:
  RuntimeABIDescriptor() = default;

  explicit RuntimeABIDescriptor(RuntimeABIKind kind) noexcept
      : Kind_(kind) {}

  [[nodiscard]] RuntimeABIKind getKind() const noexcept {
    return Kind_;
  }

  void setKind(RuntimeABIKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] bool hasValidKind() const noexcept {
    return Kind_ != RuntimeABIKind::Invalid;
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

  [[nodiscard]] basic::StringRef getTargetTriple() const noexcept {
    return basic::StringRef(TargetTriple_);
  }

  void setTargetTriple(basic::StringRef triple) {
    TargetTriple_ = triple.str();
  }

  [[nodiscard]] bool hasTargetTriple() const noexcept {
    return !TargetTriple_.empty();
  }

  [[nodiscard]] const RuntimeStringABI &getStringABI() const noexcept {
    return StringABI_;
  }

  [[nodiscard]] RuntimeStringABI &getStringABI() noexcept {
    return StringABI_;
  }

  void setStringABI(const RuntimeStringABI &abi) {
    StringABI_ = abi;
  }

  [[nodiscard]] const RuntimeSliceABI &getSliceABI() const noexcept {
    return SliceABI_;
  }

  [[nodiscard]] RuntimeSliceABI &getSliceABI() noexcept {
    return SliceABI_;
  }

  void setSliceABI(const RuntimeSliceABI &abi) {
    SliceABI_ = abi;
  }

  [[nodiscard]] const std::vector<RuntimeFunctionABI> &getRuntimeFunctions() const
      noexcept {
    return Functions_;
  }

  [[nodiscard]] std::vector<RuntimeFunctionABI> &getRuntimeFunctions() noexcept {
    return Functions_;
  }

  void addRuntimeFunction(const RuntimeFunctionABI &fn) {
    Functions_.push_back(fn);
  }

  void addRuntimeFunction(RuntimeFunctionABI &&fn) {
    Functions_.push_back(std::move(fn));
  }

  [[nodiscard]] std::size_t getRuntimeFunctionCount() const noexcept {
    return Functions_.size();
  }

  [[nodiscard]] bool hasRuntimeFunctions() const noexcept {
    return !Functions_.empty();
  }

  [[nodiscard]] const RuntimeFunctionABI *findRuntimeFunction(
      basic::StringRef name) const noexcept {
    for (const RuntimeFunctionABI &fn : Functions_) {
      if (fn.getName() == name) {
        return &fn;
      }
    }
    return nullptr;
  }

  [[nodiscard]] RuntimeFunctionABI *findRuntimeFunction(
      basic::StringRef name) noexcept {
    for (RuntimeFunctionABI &fn : Functions_) {
      if (fn.getName() == name) {
        return &fn;
      }
    }
    return nullptr;
  }

  void clearRuntimeFunctions() noexcept {
    Functions_.clear();
  }

  [[nodiscard]] bool useSetjmpExceptions() const noexcept {
    return UseSetjmpExceptions_;
  }

  void setUseSetjmpExceptions(bool value) noexcept {
    UseSetjmpExceptions_ = value;
  }

  [[nodiscard]] bool unwindTablesRequired() const noexcept {
    return UnwindTablesRequired_;
  }

  void setUnwindTablesRequired(bool value) noexcept {
    UnwindTablesRequired_ = value;
  }

  [[nodiscard]] bool shadowStackEnabled() const noexcept {
    return ShadowStackEnabled_;
  }

  void setShadowStackEnabled(bool value) noexcept {
    ShadowStackEnabled_ = value;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Kind_ != RuntimeABIKind::Invalid &&
           StringABI_.isValid() &&
           SliceABI_.isValid();
  }

  void clear() noexcept {
    Kind_ = RuntimeABIKind::Invalid;
    Name_.clear();
    TargetTriple_.clear();
    StringABI_.clear();
    SliceABI_.clear();
    Functions_.clear();
    UseSetjmpExceptions_ = false;
    UnwindTablesRequired_ = false;
    ShadowStackEnabled_ = false;
  }

private:
  RuntimeABIKind Kind_ = RuntimeABIKind::StableVeyraV1;
  std::string Name_ = "stable-veyra-v1";
  std::string TargetTriple_;
  RuntimeStringABI StringABI_;
  RuntimeSliceABI SliceABI_;
  std::vector<RuntimeFunctionABI> Functions_;
  bool UseSetjmpExceptions_ = false;
  bool UnwindTablesRequired_ = false;
  bool ShadowStackEnabled_ = false;
};

//===----------------------------------------------------------------------===//
// Runtime ABI helper
//===----------------------------------------------------------------------===//

class RuntimeABI final {
public:
  RuntimeABI() = default;

  explicit RuntimeABI(const RuntimeABIDescriptor &descriptor)
      : Descriptor_(descriptor) {}

  [[nodiscard]] const RuntimeABIDescriptor &getDescriptor() const noexcept {
    return Descriptor_;
  }

  [[nodiscard]] RuntimeABIDescriptor &getDescriptor() noexcept {
    return Descriptor_;
  }

  void setDescriptor(const RuntimeABIDescriptor &descriptor) {
    Descriptor_ = descriptor;
  }

  void setDescriptor(RuntimeABIDescriptor &&descriptor) {
    Descriptor_ = std::move(descriptor);
  }

  [[nodiscard]] RuntimeABIKind getKind() const noexcept {
    return Descriptor_.getKind();
  }

  [[nodiscard]] basic::StringRef getName() const noexcept {
    return Descriptor_.getName();
  }

  [[nodiscard]] const RuntimeFunctionABI *findFunction(
      basic::StringRef name) const noexcept {
    return Descriptor_.findRuntimeFunction(name);
  }

  [[nodiscard]] RuntimeFunctionABI *findFunction(
      basic::StringRef name) noexcept {
    return Descriptor_.findRuntimeFunction(name);
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Descriptor_.isValid();
  }

  void clear() noexcept {
    Descriptor_.clear();
  }

  [[nodiscard]] static RuntimeABIDescriptor
  createStableVeyraV1Descriptor();

private:
  RuntimeABIDescriptor Descriptor_;
};

} // namespace runtime
} // namespace veyra

#endif // VEYRA_RUNTIME_RUNTIMEABI_H