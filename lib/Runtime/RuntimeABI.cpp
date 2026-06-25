//===--- RuntimeABI.cpp - Veyra Runtime ABI Contracts ----------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Runtime ABI support for the Veyra compiler toolchain.
// This file implements stable runtime ABI helpers used to describe calling
// conventions, exported runtime entry points, value-layout rules, string/slice
// ABI shapes, and low-level runtime interoperability metadata.
//
//===----------------------------------------------------------------------===//

#include "veyra/Runtime/RuntimeABI.h"

namespace veyra {
namespace runtime {

const char *toString(RuntimeABIKind kind) noexcept {
  switch (kind) {
  case RuntimeABIKind::Invalid:
    return "Invalid";
  case RuntimeABIKind::Native:
    return "Native";
  case RuntimeABIKind::ItaniumLike:
    return "ItaniumLike";
  case RuntimeABIKind::MSVC:
    return "MSVC";
  case RuntimeABIKind::StableVeyraV1:
    return "StableVeyraV1";
  default:
    return "Invalid";
  }
}

const char *toString(RuntimeCallingConvention cc) noexcept {
  switch (cc) {
  case RuntimeCallingConvention::Invalid:
    return "Invalid";
  case RuntimeCallingConvention::C:
    return "C";
  case RuntimeCallingConvention::Fast:
    return "Fast";
  case RuntimeCallingConvention::Cold:
    return "Cold";
  case RuntimeCallingConvention::System:
    return "System";
  case RuntimeCallingConvention::Veyra:
    return "Veyra";
  default:
    return "Invalid";
  }
}

const char *toString(RuntimeValueCategory category) noexcept {
  switch (category) {
  case RuntimeValueCategory::Invalid:
    return "Invalid";
  case RuntimeValueCategory::Void:
    return "Void";
  case RuntimeValueCategory::Integer:
    return "Integer";
  case RuntimeValueCategory::Float:
    return "Float";
  case RuntimeValueCategory::Pointer:
    return "Pointer";
  case RuntimeValueCategory::Aggregate:
    return "Aggregate";
  case RuntimeValueCategory::String:
    return "String";
  case RuntimeValueCategory::Slice:
    return "Slice";
  case RuntimeValueCategory::Function:
    return "Function";
  case RuntimeValueCategory::Opaque:
    return "Opaque";
  default:
    return "Invalid";
  }
}

const char *toString(RuntimeLinkageKind kind) noexcept {
  switch (kind) {
  case RuntimeLinkageKind::Invalid:
    return "Invalid";
  case RuntimeLinkageKind::External:
    return "External";
  case RuntimeLinkageKind::Internal:
    return "Internal";
  case RuntimeLinkageKind::Weak:
    return "Weak";
  case RuntimeLinkageKind::Exported:
    return "Exported";
  default:
    return "Invalid";
  }
}

RuntimeABIDescriptor RuntimeABI::createStableVeyraV1Descriptor() {
  RuntimeABIDescriptor descriptor(RuntimeABIKind::StableVeyraV1);
  descriptor.setName("stable-veyra-v1");

  RuntimeStringABI stringABI;
  stringABI.setDataOffset(0);
  stringABI.setSizeOffset(sizeof(void *));
  stringABI.setTotalSizeInBytes(sizeof(void *) + sizeof(std::uint64_t));
  stringABI.setAlignmentInBytes(alignof(void *));
  stringABI.setNullTerminatedView(false);
  descriptor.setStringABI(stringABI);

  RuntimeSliceABI sliceABI;
  sliceABI.setDataOffset(0);
  sliceABI.setSizeOffset(sizeof(void *));
  sliceABI.setCapacityOffset(sizeof(void *) + sizeof(std::uint64_t));
  sliceABI.setTotalSizeInBytes(
      sizeof(void *) + sizeof(std::uint64_t) + sizeof(std::uint64_t));
  sliceABI.setAlignmentInBytes(alignof(void *));
  descriptor.setSliceABI(sliceABI);

  {
    RuntimeFunctionABI fn("veyra_panic");
    fn.setCallingConvention(RuntimeCallingConvention::C);
    fn.setLinkageKind(RuntimeLinkageKind::Exported);

    RuntimeTypeLayout ret(RuntimeValueCategory::Void, 0, 1);
    fn.setReturnLayout(ret);

    RuntimeTypeLayout messageLayout(RuntimeValueCategory::String,
                                    stringABI.getTotalSizeInBytes(),
                                    stringABI.getAlignmentInBytes());
    RuntimeParamABI message("message", messageLayout);
    fn.addParam(message);

    fn.addFlags(RuntimeSymbolFlags::NoReturn);
    fn.addFlags(RuntimeSymbolFlags::PanicEntry);
    fn.addFlags(RuntimeSymbolFlags::ThreadSafe);

    descriptor.addRuntimeFunction(std::move(fn));
  }

  {
    RuntimeFunctionABI fn("veyra_alloc");
    fn.setCallingConvention(RuntimeCallingConvention::C);
    fn.setLinkageKind(RuntimeLinkageKind::Exported);

    RuntimeTypeLayout ret(RuntimeValueCategory::Pointer,
                          sizeof(void *),
                          alignof(void *));
    fn.setReturnLayout(ret);

    RuntimeTypeLayout sizeLayout(RuntimeValueCategory::Integer,
                                 sizeof(std::uint64_t),
                                 alignof(std::uint64_t));
    RuntimeParamABI size("size", sizeLayout);
    fn.addParam(size);

    RuntimeTypeLayout alignLayout(RuntimeValueCategory::Integer,
                                  sizeof(std::uint64_t),
                                  alignof(std::uint64_t));
    RuntimeParamABI alignment("alignment", alignLayout);
    fn.addParam(alignment);

    fn.addFlags(RuntimeSymbolFlags::Allocator);
    fn.addFlags(RuntimeSymbolFlags::NoReturn &
                RuntimeSymbolFlags::None); // keeps flags expression-safe
    descriptor.addRuntimeFunction(std::move(fn));
  }

  {
    RuntimeFunctionABI fn("veyra_dealloc");
    fn.setCallingConvention(RuntimeCallingConvention::C);
    fn.setLinkageKind(RuntimeLinkageKind::Exported);

    RuntimeTypeLayout ret(RuntimeValueCategory::Void, 0, 1);
    fn.setReturnLayout(ret);

    RuntimeTypeLayout ptrLayout(RuntimeValueCategory::Pointer,
                                sizeof(void *),
                                alignof(void *));
    RuntimeParamABI ptr("ptr", ptrLayout);
    ptr.setNonNull(true);
    fn.addParam(ptr);

    RuntimeTypeLayout sizeLayout(RuntimeValueCategory::Integer,
                                 sizeof(std::uint64_t),
                                 alignof(std::uint64_t));
    RuntimeParamABI size("size", sizeLayout);
    fn.addParam(size);

    RuntimeTypeLayout alignLayout(RuntimeValueCategory::Integer,
                                  sizeof(std::uint64_t),
                                  alignof(std::uint64_t));
    RuntimeParamABI alignment("alignment", alignLayout);
    fn.addParam(alignment);

    fn.addFlags(RuntimeSymbolFlags::Deallocator);
    fn.addFlags(RuntimeSymbolFlags::ThreadSafe);

    descriptor.addRuntimeFunction(std::move(fn));
  }

  {
    RuntimeFunctionABI fn("veyra_memcpy");
    fn.setCallingConvention(RuntimeCallingConvention::C);
    fn.setLinkageKind(RuntimeLinkageKind::Exported);

    RuntimeTypeLayout ret(RuntimeValueCategory::Pointer,
                          sizeof(void *),
                          alignof(void *));
    fn.setReturnLayout(ret);

    RuntimeTypeLayout ptrLayout(RuntimeValueCategory::Pointer,
                                sizeof(void *),
                                alignof(void *));
    RuntimeTypeLayout sizeLayout(RuntimeValueCategory::Integer,
                                 sizeof(std::uint64_t),
                                 alignof(std::uint64_t));

    RuntimeParamABI dst("dst", ptrLayout);
    dst.setNonNull(true);
    RuntimeParamABI src("src", ptrLayout);
    src.setNonNull(true);
    RuntimeParamABI size("size", sizeLayout);

    fn.addParam(dst);
    fn.addParam(src);
    fn.addParam(size);
    fn.addFlags(RuntimeSymbolFlags::ThreadSafe);

    descriptor.addRuntimeFunction(std::move(fn));
  }

  {
    RuntimeFunctionABI fn("veyra_memset");
    fn.setCallingConvention(RuntimeCallingConvention::C);
    fn.setLinkageKind(RuntimeLinkageKind::Exported);

    RuntimeTypeLayout ret(RuntimeValueCategory::Pointer,
                          sizeof(void *),
                          alignof(void *));
    fn.setReturnLayout(ret);

    RuntimeTypeLayout ptrLayout(RuntimeValueCategory::Pointer,
                                sizeof(void *),
                                alignof(void *));
    RuntimeTypeLayout intLayout(RuntimeValueCategory::Integer,
                                sizeof(std::int32_t),
                                alignof(std::int32_t));
    RuntimeTypeLayout sizeLayout(RuntimeValueCategory::Integer,
                                 sizeof(std::uint64_t),
                                 alignof(std::uint64_t));

    RuntimeParamABI dst("dst", ptrLayout);
    dst.setNonNull(true);
    RuntimeParamABI value("value", intLayout);
    RuntimeParamABI size("size", sizeLayout);

    fn.addParam(dst);
    fn.addParam(value);
    fn.addParam(size);
    fn.addFlags(RuntimeSymbolFlags::ThreadSafe);

    descriptor.addRuntimeFunction(std::move(fn));
  }

  {
    RuntimeFunctionABI fn("veyra_string_data");
    fn.setCallingConvention(RuntimeCallingConvention::C);
    fn.setLinkageKind(RuntimeLinkageKind::Exported);

    RuntimeTypeLayout ret(RuntimeValueCategory::Pointer,
                          sizeof(const char *),
                          alignof(const char *));
    fn.setReturnLayout(ret);

    RuntimeTypeLayout strLayout(RuntimeValueCategory::String,
                                stringABI.getTotalSizeInBytes(),
                                stringABI.getAlignmentInBytes());
    RuntimeParamABI value("value", strLayout);
    fn.addParam(value);

    fn.addFlags(RuntimeSymbolFlags::Pure);
    descriptor.addRuntimeFunction(std::move(fn));
  }

  {
    RuntimeFunctionABI fn("veyra_string_size");
    fn.setCallingConvention(RuntimeCallingConvention::C);
    fn.setLinkageKind(RuntimeLinkageKind::Exported);

    RuntimeTypeLayout ret(RuntimeValueCategory::Integer,
                          sizeof(std::uint64_t),
                          alignof(std::uint64_t));
    fn.setReturnLayout(ret);

    RuntimeTypeLayout strLayout(RuntimeValueCategory::String,
                                stringABI.getTotalSizeInBytes(),
                                stringABI.getAlignmentInBytes());
    RuntimeParamABI value("value", strLayout);
    fn.addParam(value);

    fn.addFlags(RuntimeSymbolFlags::Pure);
    descriptor.addRuntimeFunction(std::move(fn));
  }

  {
    RuntimeFunctionABI fn("veyra_slice_data");
    fn.setCallingConvention(RuntimeCallingConvention::C);
    fn.setLinkageKind(RuntimeLinkageKind::Exported);

    RuntimeTypeLayout ret(RuntimeValueCategory::Pointer,
                          sizeof(void *),
                          alignof(void *));
    fn.setReturnLayout(ret);

    RuntimeTypeLayout sliceLayout(RuntimeValueCategory::Slice,
                                  sliceABI.getTotalSizeInBytes(),
                                  sliceABI.getAlignmentInBytes());
    RuntimeParamABI value("value", sliceLayout);
    fn.addParam(value);

    fn.addFlags(RuntimeSymbolFlags::Pure);
    descriptor.addRuntimeFunction(std::move(fn));
  }

  {
    RuntimeFunctionABI fn("veyra_slice_size");
    fn.setCallingConvention(RuntimeCallingConvention::C);
    fn.setLinkageKind(RuntimeLinkageKind::Exported);

    RuntimeTypeLayout ret(RuntimeValueCategory::Integer,
                          sizeof(std::uint64_t),
                          alignof(std::uint64_t));
    fn.setReturnLayout(ret);

    RuntimeTypeLayout sliceLayout(RuntimeValueCategory::Slice,
                                  sliceABI.getTotalSizeInBytes(),
                                  sliceABI.getAlignmentInBytes());
    RuntimeParamABI value("value", sliceLayout);
    fn.addParam(value);

    fn.addFlags(RuntimeSymbolFlags::Pure);
    descriptor.addRuntimeFunction(std::move(fn));
  }

  {
    RuntimeFunctionABI fn("veyra_slice_capacity");
    fn.setCallingConvention(RuntimeCallingConvention::C);
    fn.setLinkageKind(RuntimeLinkageKind::Exported);

    RuntimeTypeLayout ret(RuntimeValueCategory::Integer,
                          sizeof(std::uint64_t),
                          alignof(std::uint64_t));
    fn.setReturnLayout(ret);

    RuntimeTypeLayout sliceLayout(RuntimeValueCategory::Slice,
                                  sliceABI.getTotalSizeInBytes(),
                                  sliceABI.getAlignmentInBytes());
    RuntimeParamABI value("value", sliceLayout);
    fn.addParam(value);

    fn.addFlags(RuntimeSymbolFlags::Pure);
    descriptor.addRuntimeFunction(std::move(fn));
  }

  descriptor.setUseSetjmpExceptions(false);
  descriptor.setUnwindTablesRequired(false);
  descriptor.setShadowStackEnabled(false);

  return descriptor;
}

} // namespace runtime
} // namespace veyra