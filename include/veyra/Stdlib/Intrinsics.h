//===--- Intrinsics.h - Veyra Standard Library Intrinsic Definitions -------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public intrinsic declarations for the Veyra compiler toolchain.
// This subsystem defines stable intrinsic structures used to describe
// compiler-known operations, lowering hints, runtime bindings, argument
// contracts, and lookup helpers in a deterministic, diagnostics-friendly
// form.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_STDLIB_INTRINSICS_H
#define VEYRA_STDLIB_INTRINSICS_H

#include "veyra/Basic/StringRef.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace stdlib {

//===----------------------------------------------------------------------===//
// Intrinsic kind
//===----------------------------------------------------------------------===//

enum class IntrinsicKind : std::uint16_t {
  Invalid = 0,

  // Memory / allocation
  Alloc,
  AllocZeroed,
  Realloc,
  Free,
  MemCopy,
  MemMove,
  MemSet,
  MemCompare,

  // Panic / diagnostics
  Panic,
  PanicAssert,
  Trap,
  Unreachable,

  // Arithmetic
  AddCheckedI32,
  AddCheckedI64,
  SubCheckedI32,
  SubCheckedI64,
  MulCheckedI32,
  MulCheckedI64,
  DivCheckedI32,
  DivCheckedI64,
  RemCheckedI32,
  RemCheckedI64,

  // Bit / numeric helpers
  BitCast,
  ByteSwap16,
  ByteSwap32,
  ByteSwap64,
  CountLeadingZeros32,
  CountLeadingZeros64,
  CountTrailingZeros32,
  CountTrailingZeros64,
  PopCount32,
  PopCount64,

  // Pointer / layout
  SizeOf,
  AlignOf,
  OffsetOf,
  PtrAdd,
  PtrSub,
  PtrDiff,

  // Runtime / ABI
  RuntimeInit,
  RuntimeShutdown,
  StringData,
  StringLength,
  SliceData,
  SliceLength,
  SliceCapacity,

  // IO / system
  Print,
  PrintLn,
  ReadLine,
  Exit,

  Custom
};

[[nodiscard]] const char *toString(IntrinsicKind kind) noexcept;

//===----------------------------------------------------------------------===//
// Intrinsic category
//===----------------------------------------------------------------------===//

enum class IntrinsicCategory : std::uint8_t {
  Invalid = 0,
  Memory,
  Panic,
  Arithmetic,
  Bitwise,
  Pointer,
  Layout,
  Runtime,
  String,
  Slice,
  IO,
  System,
  Custom
};

[[nodiscard]] const char *toString(IntrinsicCategory category) noexcept;

//===----------------------------------------------------------------------===//
// Intrinsic lowering kind
//===----------------------------------------------------------------------===//

enum class IntrinsicLoweringKind : std::uint8_t {
  Invalid = 0,
  FrontendOnly,
  SemaBuiltin,
  LowerToVIR,
  LowerToLLVM,
  RuntimeCall,
  ConstantFold,
  Custom
};

[[nodiscard]] const char *toString(IntrinsicLoweringKind lowering) noexcept;

//===----------------------------------------------------------------------===//
// Intrinsic flags
//===----------------------------------------------------------------------===//

enum class IntrinsicFlags : std::uint32_t {
  None = 0u,
  Pure = 1u << 0u,
  NoReturn = 1u << 1u,
  NoThrowLike = 1u << 2u,
  CompileTimeEvaluable = 1u << 3u,
  RequiresRuntime = 1u << 4u,
  UnsafeLike = 1u << 5u,
  Variadic = 1u << 6u,
  HasSideEffects = 1u << 7u,
  ReturnsAgain = 1u << 8u
};

[[nodiscard]] inline IntrinsicFlags
operator|(IntrinsicFlags lhs, IntrinsicFlags rhs) noexcept {
  return static_cast<IntrinsicFlags>(
      static_cast<std::uint32_t>(lhs) |
      static_cast<std::uint32_t>(rhs));
}

[[nodiscard]] inline IntrinsicFlags
operator&(IntrinsicFlags lhs, IntrinsicFlags rhs) noexcept {
  return static_cast<IntrinsicFlags>(
      static_cast<std::uint32_t>(lhs) &
      static_cast<std::uint32_t>(rhs));
}

inline IntrinsicFlags &operator|=(IntrinsicFlags &lhs,
                                  IntrinsicFlags rhs) noexcept {
  lhs = lhs | rhs;
  return lhs;
}

inline IntrinsicFlags &operator&=(IntrinsicFlags &lhs,
                                  IntrinsicFlags rhs) noexcept {
  lhs = lhs & rhs;
  return lhs;
}

[[nodiscard]] inline bool hasFlag(IntrinsicFlags value,
                                  IntrinsicFlags flag) noexcept {
  return (static_cast<std::uint32_t>(value) &
          static_cast<std::uint32_t>(flag)) != 0u;
}

//===----------------------------------------------------------------------===//
// Intrinsic parameter
//===----------------------------------------------------------------------===//

class IntrinsicParam final {
public:
  IntrinsicParam() = default;

  explicit IntrinsicParam(basic::StringRef name)
      : Name_(name.str()) {}

  IntrinsicParam(basic::StringRef name,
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

  [[nodiscard]] bool isImmediate() const noexcept {
    return Immediate_;
  }

  void setImmediate(bool value) noexcept {
    Immediate_ = value;
  }

  [[nodiscard]] bool isOptional() const noexcept {
    return Optional_;
  }

  void setOptional(bool value) noexcept {
    Optional_ = value;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return !TypeName_.empty();
  }

  void clear() noexcept {
    Name_.clear();
    TypeName_.clear();
    Immediate_ = false;
    Optional_ = false;
  }

private:
  std::string Name_;
  std::string TypeName_;
  bool Immediate_ = false;
  bool Optional_ = false;
};

//===----------------------------------------------------------------------===//
// Intrinsic descriptor
//===----------------------------------------------------------------------===//

class IntrinsicDescriptor final {
public:
  IntrinsicDescriptor() = default;

  explicit IntrinsicDescriptor(IntrinsicKind kind) noexcept
      : Kind_(kind) {}

  IntrinsicDescriptor(IntrinsicKind kind,
                      basic::StringRef name)
      : Kind_(kind),
        Name_(name.str()) {}

  [[nodiscard]] IntrinsicKind getKind() const noexcept {
    return Kind_;
  }

  void setKind(IntrinsicKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] bool hasValidKind() const noexcept {
    return Kind_ != IntrinsicKind::Invalid;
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

  [[nodiscard]] IntrinsicCategory getCategory() const noexcept {
    return Category_;
  }

  void setCategory(IntrinsicCategory category) noexcept {
    Category_ = category;
  }

  [[nodiscard]] IntrinsicLoweringKind getLoweringKind() const noexcept {
    return LoweringKind_;
  }

  void setLoweringKind(IntrinsicLoweringKind lowering) noexcept {
    LoweringKind_ = lowering;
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

  [[nodiscard]] basic::StringRef getRuntimeSymbolName() const noexcept {
    return basic::StringRef(RuntimeSymbolName_);
  }

  void setRuntimeSymbolName(basic::StringRef runtimeSymbolName) {
    RuntimeSymbolName_ = runtimeSymbolName.str();
  }

  [[nodiscard]] bool hasRuntimeSymbolName() const noexcept {
    return !RuntimeSymbolName_.empty();
  }

  [[nodiscard]] const std::vector<IntrinsicParam> &getParams() const noexcept {
    return Params_;
  }

  [[nodiscard]] std::vector<IntrinsicParam> &getParams() noexcept {
    return Params_;
  }

  void addParam(const IntrinsicParam &param) {
    Params_.push_back(param);
  }

  void addParam(IntrinsicParam &&param) {
    Params_.push_back(std::move(param));
  }

  [[nodiscard]] std::size_t getParamCount() const noexcept {
    return Params_.size();
  }

  [[nodiscard]] bool hasParams() const noexcept {
    return !Params_.empty();
  }

  [[nodiscard]] const IntrinsicParam *getParam(std::size_t index) const noexcept {
    if (index >= Params_.size()) {
      return nullptr;
    }
    return &Params_[index];
  }

  [[nodiscard]] IntrinsicParam *getParam(std::size_t index) noexcept {
    if (index >= Params_.size()) {
      return nullptr;
    }
    return &Params_[index];
  }

  void clearParams() noexcept {
    Params_.clear();
  }

  [[nodiscard]] IntrinsicFlags getFlags() const noexcept {
    return Flags_;
  }

  void setFlags(IntrinsicFlags flags) noexcept {
    Flags_ = flags;
  }

  void addFlags(IntrinsicFlags flags) noexcept {
    Flags_ |= flags;
  }

  [[nodiscard]] bool hasFlag(IntrinsicFlags flag) const noexcept {
    return stdlib::hasFlag(Flags_, flag);
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Kind_ != IntrinsicKind::Invalid &&
           !Name_.empty() &&
           Category_ != IntrinsicCategory::Invalid &&
           LoweringKind_ != IntrinsicLoweringKind::Invalid &&
           !ReturnTypeName_.empty();
  }

  void clear() noexcept {
    Kind_ = IntrinsicKind::Invalid;
    Name_.clear();
    QualifiedName_.clear();
    Category_ = IntrinsicCategory::Invalid;
    LoweringKind_ = IntrinsicLoweringKind::Invalid;
    ReturnTypeName_.clear();
    RuntimeSymbolName_.clear();
    Params_.clear();
    Flags_ = IntrinsicFlags::None;
  }

private:
  IntrinsicKind Kind_ = IntrinsicKind::Invalid;
  std::string Name_;
  std::string QualifiedName_;
  IntrinsicCategory Category_ = IntrinsicCategory::Invalid;
  IntrinsicLoweringKind LoweringKind_ = IntrinsicLoweringKind::Invalid;
  std::string ReturnTypeName_;
  std::string RuntimeSymbolName_;
  std::vector<IntrinsicParam> Params_;
  IntrinsicFlags Flags_ = IntrinsicFlags::None;
};

//===----------------------------------------------------------------------===//
// Intrinsic table
//===----------------------------------------------------------------------===//

class IntrinsicTable final {
public:
  IntrinsicTable() = default;

  [[nodiscard]] const std::vector<IntrinsicDescriptor> &getIntrinsics() const
      noexcept {
    return Intrinsics_;
  }

  [[nodiscard]] std::vector<IntrinsicDescriptor> &getIntrinsics() noexcept {
    return Intrinsics_;
  }

  void addIntrinsic(const IntrinsicDescriptor &intrinsic) {
    Intrinsics_.push_back(intrinsic);
  }

  void addIntrinsic(IntrinsicDescriptor &&intrinsic) {
    Intrinsics_.push_back(std::move(intrinsic));
  }

  [[nodiscard]] std::size_t getIntrinsicCount() const noexcept {
    return Intrinsics_.size();
  }

  [[nodiscard]] bool hasIntrinsics() const noexcept {
    return !Intrinsics_.empty();
  }

  [[nodiscard]] const IntrinsicDescriptor *getIntrinsic(
      std::size_t index) const noexcept {
    if (index >= Intrinsics_.size()) {
      return nullptr;
    }
    return &Intrinsics_[index];
  }

  [[nodiscard]] IntrinsicDescriptor *getIntrinsic(
      std::size_t index) noexcept {
    if (index >= Intrinsics_.size()) {
      return nullptr;
    }
    return &Intrinsics_[index];
  }

  [[nodiscard]] const IntrinsicDescriptor *findByKind(
      IntrinsicKind kind) const noexcept {
    for (const IntrinsicDescriptor &intrinsic : Intrinsics_) {
      if (intrinsic.getKind() == kind) {
        return &intrinsic;
      }
    }
    return nullptr;
  }

  [[nodiscard]] IntrinsicDescriptor *findByKind(
      IntrinsicKind kind) noexcept {
    for (IntrinsicDescriptor &intrinsic : Intrinsics_) {
      if (intrinsic.getKind() == kind) {
        return &intrinsic;
      }
    }
    return nullptr;
  }

  [[nodiscard]] const IntrinsicDescriptor *findByName(
      basic::StringRef name) const noexcept {
    for (const IntrinsicDescriptor &intrinsic : Intrinsics_) {
      if (intrinsic.getName() == name ||
          intrinsic.getQualifiedName() == name ||
          intrinsic.getRuntimeSymbolName() == name) {
        return &intrinsic;
      }
    }
    return nullptr;
  }

  [[nodiscard]] IntrinsicDescriptor *findByName(
      basic::StringRef name) noexcept {
    for (IntrinsicDescriptor &intrinsic : Intrinsics_) {
      if (intrinsic.getName() == name ||
          intrinsic.getQualifiedName() == name ||
          intrinsic.getRuntimeSymbolName() == name) {
        return &intrinsic;
      }
    }
    return nullptr;
  }

  [[nodiscard]] bool contains(IntrinsicKind kind) const noexcept {
    return findByKind(kind) != nullptr;
  }

  [[nodiscard]] bool contains(basic::StringRef name) const noexcept {
    return findByName(name) != nullptr;
  }

  void clear() noexcept {
    Intrinsics_.clear();
  }

private:
  std::vector<IntrinsicDescriptor> Intrinsics_;
};

//===----------------------------------------------------------------------===//
// Intrinsic builders
//===----------------------------------------------------------------------===//

class Intrinsics final {
public:
  Intrinsics() = delete;

  [[nodiscard]] static IntrinsicTable createDefaultTable();

  [[nodiscard]] static IntrinsicDescriptor createAlloc();
  [[nodiscard]] static IntrinsicDescriptor createAllocZeroed();
  [[nodiscard]] static IntrinsicDescriptor createRealloc();
  [[nodiscard]] static IntrinsicDescriptor createFree();

  [[nodiscard]] static IntrinsicDescriptor createPanic();
  [[nodiscard]] static IntrinsicDescriptor createPanicAssert();
  [[nodiscard]] static IntrinsicDescriptor createTrap();
  [[nodiscard]] static IntrinsicDescriptor createUnreachable();

  [[nodiscard]] static IntrinsicDescriptor createSizeOf();
  [[nodiscard]] static IntrinsicDescriptor createAlignOf();
  [[nodiscard]] static IntrinsicDescriptor createOffsetOf();

  [[nodiscard]] static IntrinsicDescriptor createMemCopy();
  [[nodiscard]] static IntrinsicDescriptor createMemMove();
  [[nodiscard]] static IntrinsicDescriptor createMemSet();
  [[nodiscard]] static IntrinsicDescriptor createMemCompare();

  [[nodiscard]] static IntrinsicDescriptor createPrint();
  [[nodiscard]] static IntrinsicDescriptor createPrintLn();
  [[nodiscard]] static IntrinsicDescriptor createExit();
};

} // namespace stdlib
} // namespace veyra

#endif // VEYRA_STDLIB_INTRINSICS_H